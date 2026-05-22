#pragma execution_character_set("utf-8")
#include "TempHumidityChartDialog.h"
#include "MainWidget.h"  // 引入 TempHumidityDataPoint 定义
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>

TempHumidityChartDialog::TempHumidityChartDialog(const QString& deviceName,
                                                 const QVector<TempHumidityDataPoint>& historyData,
                                                 QWidget* parent)
    : QDialog(parent)
    , m_deviceName(deviceName)
    , m_historyData(historyData)
{
    setupUI();
    setupChart();
    updateChart();
}

TempHumidityChartDialog::~TempHumidityChartDialog()
{
}

void TempHumidityChartDialog::setupUI()
{
    setWindowTitle("温湿度历史数据 - " + m_deviceName);
    resize(1000, 600);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    
    // 标题
    m_titleLabel = new QLabel(m_deviceName + " - 温湿度曲线图", this);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(14);
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet("color: #2c3e50; padding: 10px;");
    
    // 创建 QCustomPlot 控件
    m_customPlot = new QCustomPlot(this);
    m_customPlot->setMinimumHeight(400);
    
    // 按钮布局
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    m_exportButton = new QPushButton("导出数据到Excel", this);
    m_exportButton->setFixedWidth(150);
    m_exportButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #3498db;"
        "   color: white;"
        "   border: none;"
        "   padding: 8px 16px;"
        "   border-radius: 4px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #2980b9;"
        "}"
    );
    
    m_closeButton = new QPushButton("关闭", this);
    m_closeButton->setFixedWidth(100);
    m_closeButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #95a5a6;"
        "   color: white;"
        "   border: none;"
        "   padding: 8px 16px;"
        "   border-radius: 4px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #7f8c8d;"
        "}"
    );
    
    connect(m_exportButton, &QPushButton::clicked, this, &TempHumidityChartDialog::onExportData);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::accept);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_exportButton);
    buttonLayout->addWidget(m_closeButton);
    
    // 添加到主布局
    mainLayout->addWidget(m_titleLabel);
    mainLayout->addWidget(m_customPlot);
    mainLayout->addLayout(buttonLayout);
}

void TempHumidityChartDialog::setupChart()
{
    // 设置图表背景
    m_customPlot->setBackground(QBrush(QColor(250, 250, 250)));
    
    // 添加两个图形：温度和湿度
    m_customPlot->addGraph();  // 图形0：温度
    m_customPlot->addGraph();  // 图形1：湿度
    
    // 配置温度曲线（红色）
    m_customPlot->graph(0)->setPen(QPen(QColor(231, 76, 60), 2));
    m_customPlot->graph(0)->setBrush(QBrush(QColor(231, 76, 60, 20)));
    m_customPlot->graph(0)->setName("温度 (°C)");
    
    // 配置湿度曲线（蓝色）
    m_customPlot->graph(1)->setPen(QPen(QColor(52, 152, 219), 2));
    m_customPlot->graph(1)->setBrush(QBrush(QColor(52, 152, 219, 20)));
    m_customPlot->graph(1)->setName("湿度 (%)");
    
    // 创建右侧Y轴（用于湿度）
    m_customPlot->yAxis2->setVisible(true);
    m_customPlot->graph(1)->setValueAxis(m_customPlot->yAxis2);
    
    // 设置坐标轴标签
    m_customPlot->xAxis->setLabel("时间");
    m_customPlot->yAxis->setLabel("温度 (°C)");
    m_customPlot->yAxis2->setLabel("湿度 (%)");
    
    // 设置X轴为时间格式
    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    dateTicker->setDateTimeFormat("hh:mm:ss");
    m_customPlot->xAxis->setTicker(dateTicker);
    
    // 美化坐标轴
    m_customPlot->xAxis->setBasePen(QPen(Qt::black, 1));
    m_customPlot->yAxis->setBasePen(QPen(Qt::black, 1));
    m_customPlot->yAxis2->setBasePen(QPen(Qt::black, 1));
    
    m_customPlot->xAxis->setTickPen(QPen(Qt::black, 1));
    m_customPlot->yAxis->setTickPen(QPen(Qt::black, 1));
    m_customPlot->yAxis2->setTickPen(QPen(Qt::black, 1));
    
    m_customPlot->xAxis->setSubTickPen(QPen(Qt::gray, 1));
    m_customPlot->yAxis->setSubTickPen(QPen(Qt::gray, 1));
    m_customPlot->yAxis2->setSubTickPen(QPen(Qt::gray, 1));
    
    // 设置网格
    m_customPlot->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    m_customPlot->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    
    // 显示图例
    m_customPlot->legend->setVisible(true);
    m_customPlot->legend->setFont(QFont("Helvetica", 9));
    m_customPlot->legend->setBrush(QBrush(QColor(255, 255, 255, 200)));
    m_customPlot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop | Qt::AlignRight);
    
    // 启用交互
    m_customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
}

void TempHumidityChartDialog::updateChart()
{
    if (m_historyData.isEmpty()) {
        QMessageBox::information(this, "提示", "暂无历史数据");
        return;
    }
    
    // 准备数据
    QVector<double> timeData, tempData, humiData;
    
    for (const TempHumidityDataPoint& point : m_historyData) {
        timeData.append(point.timestamp.toSecsSinceEpoch());
        tempData.append(point.temperature);
        humiData.append(point.humidity);
    }
    
    // 设置数据到图形
    m_customPlot->graph(0)->setData(timeData, tempData);  // 温度
    m_customPlot->graph(1)->setData(timeData, humiData);  // 湿度
    
    // 自动调整坐标轴范围
    m_customPlot->xAxis->rescale();
    m_customPlot->yAxis->rescale();
    m_customPlot->yAxis2->rescale();
    
    // 添加一些边距
    m_customPlot->yAxis->setRange(
        m_customPlot->yAxis->range().lower - 2,
        m_customPlot->yAxis->range().upper + 2
    );
    m_customPlot->yAxis2->setRange(
        m_customPlot->yAxis2->range().lower - 5,
        m_customPlot->yAxis2->range().upper + 5
    );
    
    // 重绘图表
    m_customPlot->replot();
}

void TempHumidityChartDialog::onExportData()
{
    if (m_historyData.isEmpty()) {
        QMessageBox::warning(this, "提示", "没有数据可导出！");
        return;
    }
    
    // 选择保存文件
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出温湿度数据",
        QDir::homePath() + "/" + m_deviceName + "_" + 
            QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".csv",
        "CSV 文件 (*.csv);;所有文件 (*.*)"
    );
    
    if (fileName.isEmpty()) {
        return;
    }
    
    // 写入CSV文件
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", "无法创建文件：" + fileName);
        return;
    }
    
    QTextStream out(&file);
    // Qt 6 默认使用 UTF-8 编码
    out.setEncoding(QStringConverter::Utf8);
    
    // 写入BOM头（让Excel识别UTF-8）
    out << "\xEF\xBB\xBF";
    
    // 写入表头
    out << "时间,温度(°C),湿度(%)\n";
    
    // 写入数据
    for (const TempHumidityDataPoint& point : m_historyData) {
        out << point.timestamp.toString("yyyy-MM-dd hh:mm:ss") << ","
            << QString::number(point.temperature, 'f', 2) << ","
            << QString::number(point.humidity, 'f', 2) << "\n";
    }
    
    file.close();
    
    QMessageBox::information(this, "成功", 
        QString("数据已导出到：\n%1\n\n共 %2 条记录")
            .arg(fileName)
            .arg(m_historyData.size()));
}

