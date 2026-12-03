#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QTimer>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY paletteChanged)
    Q_PROPERTY(QString ink READ ink NOTIFY paletteChanged)
    Q_PROPERTY(QString backTop READ backTop NOTIFY paletteChanged)
    Q_PROPERTY(QString backBottom READ backBottom NOTIFY paletteChanged)
    Q_PROPERTY(QString glass READ glass NOTIFY paletteChanged)
    Q_PROPERTY(QString line READ line NOTIFY paletteChanged)
    Q_PROPERTY(QString sheet READ sheet NOTIFY paletteChanged)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString accent() const { return m_accent; }
    QString accentForeground() const;
    int radius() const { return m_radius; }

    // Light is the cream look; dark swaps every surface and the ink.
    bool dark() const { return m_dark; }
    void setDark(bool dark) {
        if (dark == m_dark)
            return;
        m_dark = dark;
        emit paletteChanged();
    }
    QString ink() const { return m_dark ? "#F3EFE6" : "#111111"; }
    QString backTop() const { return m_dark ? "#1D1C1A" : "#EFECE5"; }
    QString backBottom() const { return m_dark ? "#0D0D0C" : "#DDD9D0"; }
    QString glass() const { return m_dark ? "#1AFFFFFF" : "#14000000"; }
    QString line() const { return m_dark ? "#26FFFFFF" : "#1F000000"; }
    QString sheet() const { return m_dark ? "#2A2926" : "#F5F2EB"; }

    static QString readAccent(const QString &path);

signals:
    void changed();
    void paletteChanged();

private:
    void reload();
    void refreshRounding();

    QString m_directory;
    QString m_accent = "#FFD60A";
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    bool m_dark = false;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
