#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QThread>
#include <QVector>
#include <QMessageBox>
#include <random>
#include <chrono>
#include <algorithm>

class HorseThread : public QThread {
    Q_OBJECT
signals:
    void finished(int horseId, int position);
    void progressUpdated(int horseId, int progress);

public:
    HorseThread(int id, const QString& name) : m_id(id), m_name(name), m_running(false) {
        m_gen.seed(id + std::chrono::steady_clock::now().time_since_epoch().count());
    }

    void startRace() {
        m_running = true;
        start();
    }

    void stopRace() {
        m_running = false;
        wait();
    }

    QString getName() const { return m_name; }
    int getId() const { return m_id; }

protected:
    void run() override {
        std::uniform_int_distribution<int> speedDist(20, 80);
        int progress = 0;
        
        while (m_running && progress < 100) {
            int increment = speedDist(m_gen);
            progress = std::min(100, progress + increment);
            
            emit progressUpdated(m_id, progress);
            
            int delay = 100 + speedDist(m_gen);
            msleep(delay);
        }
        
        if (progress >= 100) {
            emit finished(m_id, 0);
        }
    }

private:
    int m_id;
    QString m_name;
    bool m_running;
    std::mt19937 m_gen;
};

class RaceWindow : public QMainWindow {
    Q_OBJECT
public:
    RaceWindow(QWidget* parent = nullptr) : QMainWindow(parent), m_finishedCount(0) {
        setWindowTitle("Конные скачки");
        setMinimumSize(800, 600);
        
        QWidget* centralWidget = new QWidget(this);
        setCentralWidget(centralWidget);
        
        QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
        
        // Кнопки управления
        QHBoxLayout* buttonLayout = new QHBoxLayout();
        m_startButton = new QPushButton("Старт", this);
        m_resetButton = new QPushButton("Сброс", this);
        m_resetButton->setEnabled(false);
        
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_startButton);
        buttonLayout->addWidget(m_resetButton);
        buttonLayout->addStretch();
        
        mainLayout->addLayout(buttonLayout);
        
        // Прогресс-бары для лошадей
        QVBoxLayout* horsesLayout = new QVBoxLayout();
        QStringList horseNames = {"Гром", "Молния", "Ветер", "Стрела", "Буря"};
        
        for (int i = 0; i < 5; ++i) {
            QHBoxLayout* horseLayout = new QHBoxLayout();
            QLabel* nameLabel = new QLabel(horseNames[i] + ":", this);
            nameLabel->setMinimumWidth(80);
            
            QProgressBar* bar = new QProgressBar(this);
            bar->setMinimum(0);
            bar->setMaximum(100);
            bar->setValue(0);
            bar->setTextVisible(true);
            bar->setFormat(QString("%p%"));
            
            horseLayout->addWidget(nameLabel);
            horseLayout->addWidget(bar);
            
            horsesLayout->addLayout(horseLayout);
            
            HorseThread* thread = new HorseThread(i, horseNames[i]);
            m_horses.append(thread);
            m_bars.append(bar);
            
            connect(thread, &HorseThread::progressUpdated, this, &RaceWindow::updateHorseProgress);
            connect(thread, &HorseThread::finished, this, &RaceWindow::onHorseFinished);
        }
        
        mainLayout->addLayout(horsesLayout);
        
        // Таблица результатов
        m_resultsTable = new QTableWidget(this);
        m_resultsTable->setColumnCount(3);
        m_resultsTable->setHorizontalHeaderLabels(QStringList() << "Место" << "Имя лошади" << "Время");
        m_resultsTable->horizontalHeader()->setStretchLastSection(true);
        m_resultsTable->setRowCount(5);
        m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_resultsTable->setVisible(false);
        
        mainLayout->addWidget(m_resultsTable);
        
        connect(m_startButton, &QPushButton::clicked, this, &RaceWindow::startRace);
        connect(m_resetButton, &QPushButton::clicked, this, &RaceWindow::resetRace);
        
        m_startTime = std::chrono::steady_clock::now();
    }

private slots:
    void startRace() {
        m_startButton->setEnabled(false);
        m_resetButton->setEnabled(true);
        m_resultsTable->setVisible(false);
        m_finishedCount = 0;
        m_finishTimes.clear();
        m_finishTimes.resize(5);
        
        m_startTime = std::chrono::steady_clock::now();
        
        for (auto* horse : m_horses) {
            horse->startRace();
        }
    }
    
    void resetRace() {
        for (auto* horse : m_horses) {
            horse->stopRace();
        }
        
        for (auto* bar : m_bars) {
            bar->setValue(0);
        }
        
        m_startButton->setEnabled(true);
        m_resetButton->setEnabled(false);
        m_resultsTable->setVisible(false);
        m_finishedCount = 0;
        m_finishTimes.clear();
    }
    
    void updateHorseProgress(int horseId, int progress) {
        if (horseId >= 0 && horseId < m_bars.size()) {
            m_bars[horseId]->setValue(progress);
        }
    }
    
    void onHorseFinished(int horseId) {
        auto finishTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(finishTime - m_startTime);
        m_finishTimes[horseId] = duration.count();
        
        m_finishedCount++;
        
        if (m_finishedCount == 5) {
            showResults();
        }
    }
    
    void showResults() {
        // Создаем вектор пар (id, время) и сортируем
        QVector<QPair<int, qint64>> sortedResults;
        for (int i = 0; i < 5; ++i) {
            sortedResults.append(qMakePair(i, m_finishTimes[i]));
        }
        
        std::sort(sortedResults.begin(), sortedResults.end(), 
                  [](const QPair<int, qint64>& a, const QPair<int, qint64>& b) {
                      return a.second < b.second;
                  });
        
        m_resultsTable->setVisible(true);
        for (int i = 0; i < 5; ++i) {
            int horseId = sortedResults[i].first;
            qint64 time = sortedResults[i].second;
            
            m_resultsTable->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            m_resultsTable->setItem(i, 1, new QTableWidgetItem(m_horses[horseId]->getName()));
            m_resultsTable->setItem(i, 2, new QTableWidgetItem(QString::number(time / 1000.0, 'f', 2) + " сек"));
        }
        
        m_resultsTable->resizeColumnsToContents();
    }

private:
    QPushButton* m_startButton;
    QPushButton* m_resetButton;
    QVector<HorseThread*> m_horses;
    QVector<QProgressBar*> m_bars;
    QTableWidget* m_resultsTable;
    int m_finishedCount;
    QVector<qint64> m_finishTimes;
    std::chrono::steady_clock::time_point m_startTime;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    RaceWindow window;
    window.show();
    
    return app.exec();
}

#include "main.moc"

