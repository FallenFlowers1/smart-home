#pragma once

#include <QWidget>
#include <QPainter>
#include <QTimer>

/**
 * @brief 温湿度仪表盘控件
 * 
 * 功能：
 * 1. 绘制圆形仪表盘显示温度和湿度
 * 2. 支持平滑动画过渡
 * 3. 自定义颜色和样式
 * 
 * 技术点：
 * - QPainter 自定义绘图
 * - QConicalGradient 圆锥渐变
 * - QTimer 动画定时器
 * - 抗锯齿渲染
 */
class TempHumidityGauge : public QWidget    
{
    Q_OBJECT
    
public:
    explicit TempHumidityGauge(QWidget* parent = nullptr);
    ~TempHumidityGauge();
    
    // 设置温度（带动画效果）
    void setTemperature(double temp);
    
    // 设置湿度（带动画效果）
    void setHumidity(double humidity);
    
    // 获取当前值       
    double getTemperature() const { return m_currentTemp; }
    double getHumidity() const { return m_currentHumidity; }
    
    // 设置温度范围（用于刻度）
    void setTempRange(double min, double max);
    
    // 设置湿度范围
    void setHumidityRange(double min, double max);

protected:
    // 重写绘制事件
    void paintEvent(QPaintEvent* event) override;
    
    // 重写尺寸提示
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private slots:
    // 动画更新槽函数
    void onAnimationUpdate();

private:
    // 绘制温度仪表盘（左侧）
    void drawTemperatureGauge(QPainter& painter, const QRectF& rect);
    
    // 绘制湿度仪表盘（右侧）
    void drawHumidityGauge(QPainter& painter, const QRectF& rect);
    
    // 绘制单个仪表盘（通用方法）
    void drawGauge(QPainter& painter, const QRectF& rect, 
                   double value, double minValue, double maxValue,
                   const QString& title, const QString& unit,
                   const QColor& startColor, const QColor& endColor);
    
    // 绘制刻度
    void drawScale(QPainter& painter, const QPointF& center, double radius,
                   double minValue, double maxValue, int scaleCount);
    
    // 绘制指针
    void drawPointer(QPainter& painter, const QPointF& center, double radius,
                     double value, double minValue, double maxValue);

private:
    // 当前显示值（用于动画）
    double m_currentTemp;
    double m_currentHumidity;
    
    // 目标值（用户设置的值）
    double m_targetTemp;
    double m_targetHumidity;
    
    // 取值范围
    double m_tempMin;
    double m_tempMax;
    double m_humidityMin;
    double m_humidityMax;
    
    // 动画定时器
    QTimer* m_animationTimer;
    
    // 动画速度（每次更新的步长）
    double m_animationSpeed;
};

