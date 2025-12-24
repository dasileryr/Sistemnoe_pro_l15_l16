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
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

class WordSearchWindow : public QMainWindow {
    Q_OBJECT
public:
    WordSearchWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Поиск слова в файле");
        setMinimumSize(600, 400);
        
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
        
        // Выбор файла
        QHBoxLayout* fileLayout = new QHBoxLayout();
        QLabel* fileLabel = new QLabel("Путь к файлу:", this);
        m_fileEdit = new QLineEdit(this);
        m_fileEdit->setPlaceholderText("Выберите файл...");
        m_fileEdit->setReadOnly(true);
        
        QPushButton* browseButton = new QPushButton("Обзор...", this);
        
        fileLayout->addWidget(fileLabel);
        fileLayout->addWidget(m_fileEdit);
        fileLayout->addWidget(browseButton);
        
        mainLayout->addLayout(fileLayout);
        
        // Кнопка поиска
        m_searchButton = new QPushButton("Найти", this);
        mainLayout->addWidget(m_searchButton);
        
        // Прогресс-бар
        m_progressBar = new QProgressBar(this);
        m_progressBar->setVisible(false);
        mainLayout->addWidget(m_progressBar);
        
        // Результаты
        QLabel* resultsLabel = new QLabel("Результаты:", this);
        mainLayout->addWidget(resultsLabel);
        
        m_resultsText = new QTextEdit(this);
        m_resultsText->setReadOnly(true);
        mainLayout->addWidget(m_resultsText);
        
        connect(browseButton, &QPushButton::clicked, this, &WordSearchWindow::browseFile);
        connect(m_searchButton, &QPushButton::clicked, this, &WordSearchWindow::searchWord);
        connect(&m_watcher, &QFutureWatcher<int>::finished, this, &WordSearchWindow::onSearchFinished);
    }

private slots:
    void browseFile() {
        QString fileName = QFileDialog::getOpenFileName(this, "Выберите файл", "", "Все файлы (*.*)");
        if (!fileName.isEmpty()) {
            m_fileEdit->setText(fileName);
        }
    }
    
    void searchWord() {
        QString word = m_wordEdit->text().trimmed();
        QString filePath = m_fileEdit->text().trimmed();
        
        if (word.isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Введите слово для поиска!");
            return;
        }
        
        if (filePath.isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Выберите файл!");
            return;
        }
        
        QFile file(filePath);
        if (!file.exists()) {
            QMessageBox::warning(this, "Ошибка", "Файл не существует!");
            return;
        }
        
        m_searchButton->setEnabled(false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);
        m_resultsText->clear();
        
        // Запускаем поиск в отдельном потоке
        QFuture<int> future = QtConcurrent::run([word, filePath]() -> int {
            return countWordOccurrences(word, filePath);
        });
        
        m_watcher.setFuture(future);
    }
    
    void onSearchFinished() {
        int count = m_watcher.result();
        QString word = m_wordEdit->text();
        QString filePath = m_fileEdit->text();
        
        QString result = QString("Поиск завершен!\n\n");
        result += QString("Слово: %1\n").arg(word);
        result += QString("Путь к файлу: %1\n").arg(filePath);
        result += QString("Количество вхождений: %1\n").arg(count);
        
        m_resultsText->setPlainText(result);
        
        m_progressBar->setVisible(false);
        m_searchButton->setEnabled(true);
    }

private:
    static int countWordOccurrences(const QString& word, const QString& filePath) {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return -1; // Ошибка открытия файла
        }
        
        QTextStream in(&file);
        in.setAutoDetectUnicode(true);
        
        int count = 0;
        QRegularExpression regex(QString("\\b%1\\b").arg(QRegularExpression::escape(word)), 
                                QRegularExpression::CaseInsensitiveOption);
        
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
    QLineEdit* m_fileEdit;
    QPushButton* m_searchButton;
    QTextEdit* m_resultsText;
    QProgressBar* m_progressBar;
    QFutureWatcher<int> m_watcher;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    WordSearchWindow window;
    window.show();
    
    return app.exec();
}

#include "main.moc"

