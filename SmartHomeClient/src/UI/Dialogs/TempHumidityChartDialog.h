#pragma once
#include <QDialog>
#include <QVector>
#include <QDateTime>
#include <QPushButton>
#include <QLabel>
#include <qcustomplot.h>

struct TempHumidityDataPoint;

class TempHumidityChartDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TempHumidityChartDialog(const QString& deviceName, 
                                     const QVector<TempHumidityDataPoint>& historyData,
                                     QWidget* parent = nullptr);
    ~TempHumidityChartDialog();

private slots:
    void onExportData();  // 导出数据功能

private:
    QString m_deviceName;
    QVector<TempHumidityDataPoint> m_historyData;
    
    QCustomPlot* m_customPlot;  // QCustomPlot 图表控件
    QLabel* m_titleLabel;
    QPushButton* m_exportButton;
    QPushButton* m_closeButton;
    
    void setupUI();
    void setupChart();  // 配置图表
    void updateChart(); // 更新图表数据
};
