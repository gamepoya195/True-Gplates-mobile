/*
 * TimeController.h — reconstruction time + animation (GPlates'
 * gui/AnimationController adapted for touch: scrub, play, step like Krita's
 * animation timeline scrubber).
 */
#ifndef GPLATES_MOBILE_TIMECONTROLLER_H
#define GPLATES_MOBILE_TIMECONTROLLER_H

#include <QObject>
#include <QTimer>

namespace GPlatesMobile {

class TimeController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double timeMa READ timeMa WRITE setTimeMa NOTIFY timeChanged)
    Q_PROPERTY(double minMa READ minMa CONSTANT)
    Q_PROPERTY(double maxMa READ maxMa NOTIFY rangeChanged)
    Q_PROPERTY(bool playing READ isPlaying NOTIFY animationToggled)
    Q_PROPERTY(double speedMaPerSecond READ speedMaPerSecond WRITE setSpeedMaPerSecond NOTIFY speedChanged)
    Q_PROPERTY(int anchorPlateId READ anchorPlateId WRITE setAnchorPlateId NOTIFY anchorChanged)

public:
    explicit TimeController(QObject *parent = nullptr);

    double timeMa() const { return m_timeMa; }
    void setTimeMa(double t);

    double minMa() const { return m_minMa; }
    double maxMa() const { return m_maxMa; }
    void setRange(double minMa, double maxMa);

    bool isPlaying() const { return m_playing; }
    double speedMaPerSecond() const { return m_speedMaPerSecond; }
    void setSpeedMaPerSecond(double s);

    int anchorPlateId() const { return m_anchorPlateId; }
    void setAnchorPlateId(int id);

public slots:
    void step(double deltaMa) { setTimeMa(m_timeMa + deltaMa); }
    void togglePlay();
    void stop() { setPlaying(false); }

signals:
    void timeChanged();
    void rangeChanged();
    void animationToggled(bool playing);
    void speedChanged();
    void anchorChanged();

private:
    void setPlaying(bool playing);
    void onTick();

    double m_timeMa = 0.0;
    double m_minMa = 0.0;
    double m_maxMa = 410.0;       // GPlates' default reconstruction range
    bool m_playing = false;
    double m_speedMaPerSecond = 5.0;
    int m_anchorPlateId = 0;      // GPlates default anchor plate
    QTimer m_ticker;
    qint64 m_lastTickMs = 0;
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_TIMECONTROLLER_H
