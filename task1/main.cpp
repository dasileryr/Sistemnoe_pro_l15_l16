#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <QThread>
#include <QVector>
#include <QColor>
#include <QTimer>
#include <random>
#include <chrono>

class DancingBarThread : public QThread {
    Q_OBJECT
public:
    DancingBarThread(QProgressBar* bar, int id) : m_bar(bar), m_id(id), m_running(false) {
        m_gen.seed(id + std::chrono::steady_clock::now().time_since_epoch().count());
    }

    void startDancing() {
        m_running = true;
        start();
    }

    void stopDancing() {
        m_running = false;
        wait();
    }

protected:
    void run() override {
        std::uniform_int_distribution<int> speedDist(10, 50);
        std::uniform_int_distribution<int> valueDist(0, 100);
        std::uniform_int_distribution<int> colorDist(0, 255);
        
        while (m_running) {
            int increment = speedDist(m_gen);
            int currentValue = m_bar->value();
            int newValue = currentValue + increment;
            
            if (newValue > 100) {
                newValue = valueDist(m_gen);
            }
            
            int r = colorDist(m_gen);
            int g = colorDist(m_gen);
            int b = colorDist(m_gen);
            
            QMetaObject::invokeMethod(m_bar, [this, newValue, r, g, b]() {
                m_bar->setValue(newValue);
                QString style = QString("QProgressBar::chunk { background-color: rgb(%1, %2, %3); }")
                    .arg(r).arg(g).arg(b);
                m_bar->setStyleSheet(style);
            }, Qt::QueuedConnection);
            
            msleep(100);
        }
    }

private:
    QProgressBar* m_bar;
    int m_id;
    bool m_running;
    std::mt19937 m_gen;
};

class DancingBarsWindow : public QMainWindow {
    Q_OBJECT
public:
    DancingBarsWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Танцующие прогресс-бары");
        setMinimumSize(600, 400);
        
        QWidget* centralWidget = new QWidget(this);
        setCentralWidget(centralWidget);
        
        QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
        
        // Контролы
        QHBoxLayout* controlsLayout = new QHBoxLayout();
        QLabel* countLabel = new QLabel("Количество баров:", this);
        m_countSpinBox = new QSpinBox(this);
        m_countSpinBox->setMinimum(1);
        m_countSpinBox->setMaximum(20);
        m_countSpinBox->setValue(5);
        
        m_startButton = new QPushButton("Старт", this);
        m_stopButton = new QPushButton("Стоп", this);
        m_stopButton->setEnabled(false);
        
        controlsLayout->addWidget(countLabel);
        controlsLayout->addWidget(m_countSpinBox);
        controlsLayout->addStretch();
        controlsLayout->addWidget(m_startButton);
        controlsLayout->addWidget(m_stopButton);
        
        mainLayout->addLayout(controlsLayout);
        
        // Область для прогресс-баров
        m_barsWidget = new QWidget(this);
        m_barsLayout = new QVBoxLayout(m_barsWidget);
        m_barsLayout->addStretch();
        mainLayout->addWidget(m_barsWidget);
        
        connect(m_startButton, &QPushButton::clicked, this, &DancingBarsWindow::startDancing);
        connect(m_stopButton, &QPushButton::clicked, this, &DancingBarsWindow::stopDancing);
        connect(m_countSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), 
                this, &DancingBarsWindow::onCountChanged);
        
        createBars();
    }

private slots:
    void startDancing() {
        m_startButton->setEnabled(false);
        m_stopButton->setEnabled(true);
        m_countSpinBox->setEnabled(false);
        
        for (auto* thread : m_threads) {
            thread->startDancing();
        }
    }
    
    void stopDancing() {
        m_startButton->setEnabled(true);
        m_stopButton->setEnabled(false);
        m_countSpinBox->setEnabled(true);
        
        for (auto* thread : m_threads) {
            thread->stopDancing();
        }
    }
    
    void onCountChanged() {
        if (m_stopButton->isEnabled()) {
            // Если бары запущены, не обновляем
            return;
        }
        createBars();
    }

private:
    void createBars() {
        // Очистка существующих баров
        for (auto* thread : m_threads) {
            thread->stopDancing();
            delete thread;
        }
        m_threads.clear();
        
        QLayoutItem* item;
        while ((item = m_barsLayout->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        
        int count = m_countSpinBox->value();
        for (int i = 0; i < count; ++i) {
            QProgressBar* bar = new QProgressBar(m_barsWidget);
            bar->setMinimum(0);
            bar->setMaximum(100);
            bar->setValue(0);
            bar->setTextVisible(true);
            bar->setFormat(QString("Бар %1: %p%").arg(i + 1));
            m_barsLayout->addWidget(bar);
            
            DancingBarThread* thread = new DancingBarThread(bar, i);
            m_threads.append(thread);
        }
        m_barsLayout->addStretch();
    }

    QSpinBox* m_countSpinBox;
    QPushButton* m_startButton;
    QPushButton* m_stopButton;
    QWidget* m_barsWidget;
    QVBoxLayout* m_barsLayout;
    QVector<DancingBarThread*> m_threads;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    DancingBarsWindow window;
    window.show();
    
    return app.exec();
}

#include "main.moc"

