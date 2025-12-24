#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QProgressBar>
#include <QFuture>
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QMessageBox>
#include <QBigInteger>
#include <QString>
#include <vector>

class FibonacciWindow : public QMainWindow {
    Q_OBJECT
public:
    FibonacciWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Числа Фибоначчи");
        setMinimumSize(600, 500);
        
        QWidget* centralWidget = new QWidget(this);
        setCentralWidget(centralWidget);
        
        QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
        
        // Ввод границы
        QHBoxLayout* inputLayout = new QHBoxLayout();
        QLabel* limitLabel = new QLabel("Граница (N):", this);
        m_limitEdit = new QLineEdit(this);
        m_limitEdit->setPlaceholderText("Введите число N");
        m_limitEdit->setValidator(new QIntValidator(0, 10000, this));
        
        inputLayout->addWidget(limitLabel);
        inputLayout->addWidget(m_limitEdit);
        
        mainLayout->addLayout(inputLayout);
        
        // Кнопка вычисления
        m_calculateButton = new QPushButton("Вычислить", this);
        mainLayout->addWidget(m_calculateButton);
        
        // Прогресс-бар
        m_progressBar = new QProgressBar(this);
        m_progressBar->setVisible(false);
        mainLayout->addWidget(m_progressBar);
        
        // Результаты
        QLabel* resultsLabel = new QLabel("Результаты:", this);
        mainLayout->addWidget(resultsLabel);
        
        m_resultsText = new QTextEdit(this);
        m_resultsText->setReadOnly(true);
        m_resultsText->setFont(QFont("Courier", 10));
        mainLayout->addWidget(m_resultsText);
        
        // Статистика
        m_statsLabel = new QLabel("", this);
        mainLayout->addWidget(m_statsLabel);
        
        connect(m_calculateButton, &QPushButton::clicked, this, &FibonacciWindow::calculateFibonacci);
        connect(&m_watcher, &QFutureWatcher<QString>::finished, this, &FibonacciWindow::onCalculationFinished);
    }

private slots:
    void calculateFibonacci() {
        bool ok;
        int limit = m_limitEdit->text().toInt(&ok);
        
        if (!ok || limit < 0) {
            QMessageBox::warning(this, "Ошибка", "Введите корректное положительное число!");
            return;
        }
        
        m_calculateButton->setEnabled(false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0); // Неопределенный прогресс
        m_resultsText->clear();
        m_statsLabel->clear();
        
        // Запускаем вычисление в отдельном потоке
        QFuture<QString> future = QtConcurrent::run([limit]() -> QString {
            return calculateFibonacciNumbers(limit);
        });
        
        m_watcher.setFuture(future);
    }
    
    void onCalculationFinished() {
        QString result = m_watcher.result();
        m_resultsText->setPlainText(result);
        
        // Подсчет количества чисел
        QStringList lines = result.split('\n', Qt::SkipEmptyParts);
        int count = 0;
        for (const QString& line : lines) {
            if (line.contains("F(")) {
                count++;
            }
        }
        
        m_statsLabel->setText(QString("Найдено чисел Фибоначчи: %1").arg(count));
        
        m_progressBar->setVisible(false);
        m_calculateButton->setEnabled(true);
    }

private:
    static QString calculateFibonacciNumbers(int limit) {
        QString result;
        result += "Числа Фибоначчи от 0 до " + QString::number(limit) + ":\n\n";
        
        if (limit >= 0) {
            result += "F(0) = 0\n";
        }
        if (limit >= 1) {
            result += "F(1) = 1\n";
        }
        
        qulonglong fib0 = 0;
        qulonglong fib1 = 1;
        int n = 2;
        
        while (true) {
            qulonglong fibNext = fib0 + fib1;
            
            if (fibNext > static_cast<qulonglong>(limit)) {
                break;
            }
            
            result += QString("F(%1) = %2\n").arg(n).arg(fibNext);
            
            fib0 = fib1;
            fib1 = fibNext;
            n++;
            
            // Проверка на переполнение
            if (fibNext > ULLONG_MAX / 2) {
                result += "\n... (дальнейшие вычисления могут привести к переполнению)\n";
                break;
            }
        }
        
        return result;
    }

    QLineEdit* m_limitEdit;
    QPushButton* m_calculateButton;
    QTextEdit* m_resultsText;
    QProgressBar* m_progressBar;
    QLabel* m_statsLabel;
    QFutureWatcher<QString> m_watcher;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    FibonacciWindow window;
    window.show();
    
    return app.exec();
}

#include "main.moc"

