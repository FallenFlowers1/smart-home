#pragma execution_character_set("utf-8")
#include "TempHumidityGauge.h"
#include <QPainter>
#include <QPainterPath>
#include <QDebug>
#include <QtMath>

TempHumidityGauge::TempHumidityGauge(QWidget* parent)
    : QWidget(parent)
    , m_currentTemp(0.0)
    , m_currentHumidity(0.0)
    , m_targetTemp(0.0)
    , m_targetHumidity(0.0)
    , m_tempMin(-10.0)
    , m_tempMax(50.0)
    , m_humidityMin(0.0)
    , m_humidityMax(100.0)
    , m_animationSpeed(0.5)  
{
    m_animationTimer = new QTimer(this);
    m_animationTimer->setInterval(33);  
    connect(m_animationTimer, &QTimer::timeout, this, &TempHumidityGauge::onAnimationUpdate);
    
    // 设置最小尺寸
    setMinimumSize(300, 160);
    
    qDebug() << "TempHumidityGauge 控件已创建";
}

TempHumidityGauge::~TempHumidityGauge()
{
    qDebug() << "TempHumidityGauge 控件已销毁";
}

void TempHumidityGauge::setTemperature(double temp)
{
    m_targetTemp = temp;
    
    // 启动动画定时器
    if (!m_animationTimer->isActive()) {
        m_animationTimer->start();
    }
    
    qDebug() << "设置温度：" << temp << "°C";
}

void TempHumidityGauge::setHumidity(double humidity)
{
    m_targetHumidity = humidity;
    
    // 启动动画定时器
    if (!m_animationTimer->isActive()) {
        m_animationTimer->start();
    }
    
    qDebug() << "设置湿度：" << humidity << "%";
}

void TempHumidityGauge::setTempRange(double min, double max)
{
    m_tempMin = min;
    m_tempMax = max;
    update();  // 重新绘制
}

void TempHumidityGauge::setHumidityRange(double min, double max)
{
    m_humidityMin = min;
    m_humidityMax = max;
    update();
}

QSize TempHumidityGauge::sizeHint() const
{
    return QSize(400, 200);
}

QSize TempHumidityGauge::minimumSizeHint() const
{
    return QSize(300, 160);
}

// ==================== 动画更新 ====================

void TempHumidityGauge::onAnimationUpdate()
{
    bool needUpdate = false;
    
    // 温度动画
    if (qAbs(m_currentTemp - m_targetTemp) > 0.1) {
        if (m_currentTemp < m_targetTemp) {
            m_currentTemp += m_animationSpeed;
            if (m_currentTemp > m_targetTemp) {
                m_currentTemp = m_targetTemp;
            }
        } else {
            m_currentTemp -= m_animationSpeed;
            if (m_currentTemp < m_targetTemp) {
                m_currentTemp = m_targetTemp;
            }
        }
        needUpdate = true;
    }
    
    // 湿度动画
    if (qAbs(m_currentHumidity - m_targetHumidity) > 0.1) {
        if (m_currentHumidity < m_targetHumidity) {
            m_currentHumidity += m_animationSpeed;
            if (m_currentHumidity > m_targetHumidity) {
                m_currentHumidity = m_targetHumidity;
            }
        } else {
            m_currentHumidity -= m_animationSpeed;
            if (m_currentHumidity < m_targetHumidity) {
                m_currentHumidity = m_targetHumidity;
            }
        }
        needUpdate = true;
    }
    
    // 如果动画完成，停止定时器
    if (!needUpdate) {
        m_animationTimer->stop();
    }
    
    // 触发重绘
    if (needUpdate) {
        update();
    }
}

// ==================== 绘制事件 ====================

void TempHumidityGauge::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    
    // 开启抗锯齿
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    
    // 填充背景
    painter.fillRect(rect(), QColor(255, 255, 255));
    
    // 计算每个仪表盘的区域
    int gaugeWidth = width() / 2;  // 一半显示温度，一半显示湿度
    int margin = 10;
    
    QRectF tempRect(margin, margin, gaugeWidth - 2 * margin, height() - 2 * margin);
    QRectF humidityRect(gaugeWidth + margin, margin, gaugeWidth - 2 * margin, height() - 2 * margin);
    
    // 绘制温度仪表盘
    drawTemperatureGauge(painter, tempRect);
    
    // 绘制湿度仪表盘
    drawHumidityGauge(painter, humidityRect);
}

// ==================== 绘制温度仪表盘 ====================

void TempHumidityGauge::drawTemperatureGauge(QPainter& painter, const QRectF& rect)
{
    // 温度仪表盘：蓝色（低温）到红色（高温）
    QColor startColor(52, 152, 219);   // 蓝色
    QColor endColor(231, 76, 60);      // 红色
    
    drawGauge(painter, rect, m_currentTemp, m_tempMin, m_tempMax,
              "温度", "°C", startColor, endColor);
}

// ==================== 绘制湿度仪表盘 ====================

void TempHumidityGauge::drawHumidityGauge(QPainter& painter, const QRectF& rect)
{
    // 湿度仪表盘：浅蓝到深蓝
    QColor startColor(174, 214, 241);  // 浅蓝
    QColor endColor(41, 128, 185);     // 深蓝
    
    drawGauge(painter, rect, m_currentHumidity, m_humidityMin, m_humidityMax,
              "湿度", "%", startColor, endColor);
}

// ==================== 绘制通用仪表盘 ====================

void TempHumidityGauge::drawGauge(QPainter& painter, const QRectF& rect,
                                   double value, double minValue, double maxValue,
                                   const QString& title, const QString& unit,
                                   const QColor& startColor, const QColor& endColor)
{
    // 计算仪表盘中心和半径
    QPointF center(rect.center().x(), rect.top() + rect.height() * 0.6);
    double radius = qMin(rect.width(), rect.height()) * 0.35;
    
    // 1. 绘制标题
    painter.save();
    QFont titleFont = painter.font();
    titleFont.setPointSize(12);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(QColor(50, 50, 50));
    painter.drawText(rect.adjusted(0, 0, 0, -rect.height() + 30), 
                     Qt::AlignCenter, title);
    painter.restore();
    
    // 2. 绘制背景圆弧（灰色）
    painter.save();
    painter.setPen(QPen(QColor(220, 220, 220), 10, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(QRectF(center.x() - radius, center.y() - radius, 
                           radius * 2, radius * 2),
                    -225 * 16, 270 * 16);  // 从-225度开始，画270度（Qt角度单位是1/16度）
    painter.restore();
    
    // 3. 绘制进度圆弧（渐变色）
    double percentage = (value - minValue) / (maxValue - minValue);
    percentage = qBound(0.0, percentage, 1.0);  // 限制在0-1之间
    
    // 创建圆锥渐变
    QConicalGradient gradient(center, -135);  // 从-135度开始
    gradient.setColorAt(0.0, startColor);
    gradient.setColorAt(1.0, endColor);
    
    painter.save();
    painter.setPen(QPen(QBrush(gradient), 10, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(QRectF(center.x() - radius, center.y() - radius,
                           radius * 2, radius * 2),
                    -225 * 16, percentage * 270 * 16);
    painter.restore();
    
    // 4. 绘制刻度
    drawScale(painter, center, radius, minValue, maxValue, 6);
    
    // 5. 绘制中心数值
    painter.save();
    QFont valueFont = painter.font();
    valueFont.setPointSize(18);
    valueFont.setBold(true);
    painter.setFont(valueFont);
    painter.setPen(QColor(50, 50, 50));
    QString valueText = QString::number(value, 'f', 1) + unit;
    painter.drawText(QRectF(center.x() - radius, center.y() - 20,
                            radius * 2, 40),
                     Qt::AlignCenter, valueText);
    painter.restore();
}

// ==================== 绘制刻度 ====================

void TempHumidityGauge::drawScale(QPainter& painter, const QPointF& center, double radius,
                                   double minValue, double maxValue, int scaleCount)
{
    painter.save();
    
    // 绘制刻度线和数值
    double startAngle = -225.0;  // 起始角度
    double endAngle = 45.0;      // 结束角度
    double angleRange = endAngle - startAngle;  // 总角度范围
    
    for (int i = 0; i <= scaleCount; ++i) {
        double angle = startAngle + (angleRange * i / scaleCount);
        double radians = qDegreesToRadians(angle);
        
        // 计算刻度线的起点和终点
        double x1 = center.x() + (radius - 15) * qCos(radians);
        double y1 = center.y() + (radius - 15) * qSin(radians);
        double x2 = center.x() + (radius - 5) * qCos(radians);
        double y2 = center.y() + (radius - 5) * qSin(radians);
        
        // 绘制刻度线
        painter.setPen(QPen(QColor(150, 150, 150), 2));
        painter.drawLine(QPointF(x1, y1), QPointF(x2, y2));
        
        // 绘制刻度数值（可选，如果空间够的话）
        double scaleValue = minValue + (maxValue - minValue) * i / scaleCount;
        double textX = center.x() + (radius - 30) * qCos(radians);
        double textY = center.y() + (radius - 30) * qSin(radians);
        
        painter.setFont(QFont("Arial", 8));
        painter.setPen(QColor(100, 100, 100));
        painter.drawText(QRectF(textX - 20, textY - 10, 40, 20),
                         Qt::AlignCenter, QString::number(scaleValue, 'f', 0));
    }
    
    painter.restore();
}

// ==================== 绘制指针（可选，暂不使用） ====================

void TempHumidityGauge::drawPointer(QPainter& painter, const QPointF& center, double radius,
                                     double value, double minValue, double maxValue)
{
    Q_UNUSED(painter);
    Q_UNUSED(center);
    Q_UNUSED(radius);
    Q_UNUSED(value);
    Q_UNUSED(minValue);
    Q_UNUSED(maxValue);
}

