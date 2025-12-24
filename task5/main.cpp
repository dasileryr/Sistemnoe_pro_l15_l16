#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QFileDialog>
#include <QProgressBar>
#include <QFuture>
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QMessageBox>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QFileInfo>

struct SearchResult {
    QString fileName;
    QString filePath;
    int count;
};

class DirectorySearchWindow : public QMainWindow {
    Q_OBJECT
public:
    DirectorySearchWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Поиск слова в директории");
        setMinimumSize(800, 600);
        
        QWidget* centralWidget = new QWidget(this);
        setCentralWidget(centralWidget);
        
        QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
        
        // Ввод слова
        QHBoxLayout* wordLayout = new QHBoxLayout();
        QLabel* wordLabel = new QLabel("Слово для поиска:", this);
        m_wordEdit = new QLineEdit(this);
        m_wordEdit->setPlaceholderText("Введите слово");
        
        wordLayout->addWidget(wordLabel);
        wordLayout->addWidget(m_wordEdit);
        
        mainLayout->addLayout(wordLayout);
        
        // Выбор директории
        QHBoxLayout* dirLayout = new QHBoxLayout();
        QLabel* dirLabel = new QLabel("Путь к директории:", this);
        m_dirEdit = new QLineEdit(this);
        m_dirEdit->setPlaceholderText("Выберите директорию...");
        m_dirEdit->setReadOnly(true);
        
        QPushButton* browseButton = new QPushButton("Обзор...", this);
        
        dirLayout->addWidget(dirLabel);
        dirLayout->addWidget(m_dirEdit);
        dirLayout->addWidget(browseButton);
        
        mainLayout->addLayout(dirLayout);
        
        // Кнопка поиска
        m_searchButton = new QPushButton("Найти", this);
        mainLayout->addWidget(m_searchButton);
        
        // Прогресс-бар
        m_progressBar = new QProgressBar(this);
        m_progressBar->setVisible(false);
        mainLayout->addWidget(m_progressBar);
        
        // Результаты
        QLabel* resultsLabel = new QLabel("Результаты поиска:", this);
        mainLayout->addWidget(resultsLabel);
        
        m_resultsText = new QTextEdit(this);
        m_resultsText->setReadOnly(true);
        m_resultsText->setFont(QFont("Courier", 9));
        mainLayout->addWidget(m_resultsText);
        
        connect(browseButton, &QPushButton::clicked, this, &DirectorySearchWindow::browseDirectory);
        connect(m_searchButton, &QPushButton::clicked, this, &DirectorySearchWindow::searchWord);
        connect(&m_watcher, &QFutureWatcher<QVector<SearchResult>>::finished, this, &DirectorySearchWindow::onSearchFinished);
    }

private slots:
    void browseDirectory() {
        QString dirPath = QFileDialog::getExistingDirectory(this, "Выберите директорию", "");
        if (!dirPath.isEmpty()) {
            m_dirEdit->setText(dirPath);
        }
    }
    
    void searchWord() {
        QString word = m_wordEdit->text().trimmed();
        QString dirPath = m_dirEdit->text().trimmed();
        
        if (word.isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Введите слово для поиска!");
            return;
        }
        
        if (dirPath.isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Выберите директорию!");
            return;
        }
        
        QDir dir(dirPath);
        if (!dir.exists()) {
            QMessageBox::warning(this, "Ошибка", "Директория не существует!");
            return;
        }
        
        m_searchButton->setEnabled(false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);
        m_resultsText->clear();
        
        // Запускаем поиск в отдельном потоке
        QFuture<QVector<SearchResult>> future = QtConcurrent::run([word, dirPath]() -> QVector<SearchResult> {
            return searchWordInDirectory(word, dirPath);
        });
        
        m_watcher.setFuture(future);
    }
    
    void onSearchFinished() {
        QVector<SearchResult> results = m_watcher.result();
        
        QString report = "ОТЧЕТ О ПОИСКЕ\n";
        report += QString(60, '=') + "\n\n";
        
        if (results.isEmpty()) {
            report += "Слово не найдено ни в одном файле.\n";
        } else {
            int totalFiles = 0;
            int totalOccurrences = 0;
            
            for (const SearchResult& result : results) {
                if (result.count > 0) {
                    report += QString("Название файла: %1\n").arg(result.fileName);
                    report += QString("Путь к файлу: %1\n").arg(result.filePath);
                    report += QString("Количество вхождений слова: %1\n").arg(result.count);
                    report += "\n";
                    
                    totalFiles++;
                    totalOccurrences += result.count;
                }
            }
            
            report += QString(60, '=') + "\n";
            report += QString("Всего файлов с совпадениями: %1\n").arg(totalFiles);
            report += QString("Всего вхождений: %1\n").arg(totalOccurrences);
        }
        
        m_resultsText->setPlainText(report);
        
        m_progressBar->setVisible(false);
        m_searchButton->setEnabled(true);
    }

private:
    static QVector<SearchResult> searchWordInDirectory(const QString& word, const QString& dirPath) {
        QVector<SearchResult> results;
        QDir dir(dirPath);
        
        // Рекурсивный поиск всех файлов
        QRegularExpression regex(QString("\\b%1\\b").arg(QRegularExpression::escape(word)), 
                             QRegularExpression::CaseInsensitiveOption);
        
        searchInDirectoryRecursive(dir, word, regex, results);
        
        return results;
    }
    
    static void searchInDirectoryRecursive(const QDir& dir, const QString& word, 
                                          const QRegularExpression& regex, 
                                          QVector<SearchResult>& results) {
        // Получаем все файлы в текущей директории
        QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
        
        for (const QFileInfo& fileInfo : fileList) {
            int count = countWordInFile(word, fileInfo.absoluteFilePath(), regex);
            
            SearchResult result;
            result.fileName = fileInfo.fileName();
            result.filePath = fileInfo.absoluteFilePath();
            result.count = count;
            results.append(result);
        }
        
        // Рекурсивно обрабатываем поддиректории
        QFileInfoList dirList = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo& dirInfo : dirList) {
            QDir subDir(dirInfo.absoluteFilePath());
            searchInDirectoryRecursive(subDir, word, regex, results);
        }
    }
    
    static int countWordInFile(const QString& word, const QString& filePath, 
                              const QRegularExpression& regex) {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return 0; // Не удалось открыть файл
        }
        
        QTextStream in(&file);
        in.setAutoDetectUnicode(true);
        
        int count = 0;
        while (!in.atEnd()) {
            QString line = in.readLine();
            QRegularExpressionMatchIterator it = regex.globalMatch(line);
            while (it.hasNext()) {
                it.next();
                count++;
            }
        }
        
        file.close();
        return count;
    }

    QLineEdit* m_wordEdit;
    QLineEdit* m_dirEdit;
    QPushButton* m_searchButton;
    QTextEdit* m_resultsText;
    QProgressBar* m_progressBar;
    QFutureWatcher<QVector<SearchResult>> m_watcher;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    DirectorySearchWindow window;
    window.show();
    
    return app.exec();
}

#include "main.moc"

