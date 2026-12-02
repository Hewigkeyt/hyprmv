#pragma once

#include <QObject>
#include <QDateTime>
#include <QStringList>
#include <QVariantList>
#include <QImage>
#include <QVector>

class ViewerController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)
    Q_PROPERTY(QStringList files READ files NOTIFY filesChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentChanged)
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentChanged)
    Q_PROPERTY(QString currentUrl READ currentUrl NOTIFY currentChanged)
    Q_PROPERTY(QString displayName READ displayName NOTIFY currentChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY currentChanged)
    Q_PROPERTY(QVariantList metadata READ metadata NOTIFY metadataChanged)
    Q_PROPERTY(int rotation READ rotation NOTIFY transformChanged)
    Q_PROPERTY(bool mirrored READ mirrored NOTIFY transformChanged)
    Q_PROPERTY(bool hasImage READ hasImage NOTIFY currentChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY editStateChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY editStateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY editStateChanged)
    Q_PROPERTY(int imageWidth READ imageWidth NOTIFY editStateChanged)
    Q_PROPERTY(int imageHeight READ imageHeight NOTIFY editStateChanged)
    Q_PROPERTY(bool browseMode READ browseMode NOTIFY browseChanged)
    Q_PROPERTY(bool browseLoading READ browseLoading NOTIFY browseChanged)
    Q_PROPERTY(QString browsePath READ browsePath NOTIFY browseChanged)
    Q_PROPERTY(QVariantList browseEntries READ browseEntries NOTIFY browseEntriesChanged)
    Q_PROPERTY(bool browseHasImages READ browseHasImages NOTIFY browseChanged)
    Q_PROPERTY(QString themeName READ themeName WRITE setThemeName NOTIFY appearanceChanged)
    Q_PROPERTY(double windowOpacity READ windowOpacity WRITE setWindowOpacity NOTIFY appearanceChanged)
    Q_PROPERTY(QString iconTheme READ iconTheme WRITE setIconTheme NOTIFY appearanceChanged)
    Q_PROPERTY(bool thumbnailsVisible READ thumbnailsVisible WRITE setThumbnailsVisible NOTIFY appearanceChanged)
    Q_PROPERTY(QStringList iconThemes READ iconThemes CONSTANT)

public:
    bool saving() const { return m_saving; }
    explicit ViewerController(QObject *parent = nullptr);

    QStringList files() const { return m_files; }
    int currentIndex() const { return m_index; }
    QString currentPath() const;
    QString currentUrl() const;
    QString displayName() const;
    QString statusText() const;
    QVariantList metadata() const { return m_metadata; }
    Q_INVOKABLE void requestMetadata();
    int rotation() const { return m_rotation; }
    bool mirrored() const { return m_mirrored; }
    bool hasImage() const { return m_index >= 0 && m_index < m_files.size(); }
    bool dirty() const { return m_dirty; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int imageWidth() const;
    int imageHeight() const;
    bool browseMode() const { return m_browseMode; }
    bool browseLoading() const { return m_browseLoading && m_browseMode; }
    QString browsePath() const { return m_browsePath; }
    QVariantList browseEntries() const { return m_browseEntries; }
    bool browseHasImages() const { return m_browseHasImages; }
    QString themeName() const { return m_themeName; }
    double windowOpacity() const { return m_windowOpacity; }
    QString iconTheme() const { return m_iconTheme; }
    bool thumbnailsVisible() const { return m_thumbnailsVisible; }
    QStringList iconThemes() const { return m_iconThemes; }
    void setThemeName(const QString &name);
    void setWindowOpacity(double opacity);
    void setIconTheme(const QString &name);
    void setThumbnailsVisible(bool visible);

    Q_INVOKABLE void open(const QString &path);
    Q_INVOKABLE void openMany(const QStringList &paths);
    Q_INVOKABLE void setCurrentIndex(int index);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void rotateLeft();
    Q_INVOKABLE void rotateRight();
    Q_INVOKABLE void mirror();
    Q_INVOKABLE bool saveAs(const QString &destination);
    Q_INVOKABLE bool saveOverwrite();
    Q_INVOKABLE bool crop(int x, int y, int width, int height);
    Q_INVOKABLE bool resizeImage(int width, int height);
    Q_INVOKABLE bool adjust(int brightness, int contrast, int saturation);
    Q_INVOKABLE QString colorPreview(int brightness, int contrast, int saturation);
    QImage colorPreviewImage(const QString &id) const;
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void discardEdits();
    Q_INVOKABLE bool copyImage();
    Q_INVOKABLE bool moveToTrash();
    Q_INVOKABLE void revealInHyprfm();
    Q_INVOKABLE QString thumbnailUrl(int index) const;
    Q_INVOKABLE QString nextPreloadUrl() const;
    Q_INVOKABLE void openBrowse(const QString &path = {});
    Q_INVOKABLE void browseUp();
    Q_INVOKABLE void activateBrowseEntry(int index);
    Q_INVOKABLE void openBrowseImage(const QString &path);
    Q_INVOKABLE void viewBrowseFolder();
    Q_INVOKABLE void returnToBrowse();

signals:
    void savingChanged();
    void saveFinished(bool success);
    void filesChanged();
    void currentChanged();
    void transformChanged();
    void editStateChanged();
    void browseChanged();
    void browseEntriesChanged();
    void imageCollectionOpening();
    void appearanceChanged();
    void metadataChanged();
    void error(const QString &message);

private:
    static bool isImage(const QString &path);
    void loadDirectory(const QString &path, const QString &preferred = {});
    void resetTransform();
    bool ensureWorkingImage();
    bool pushEdit(const QImage &image);
    bool writePreview(const QImage &image);
    void notifyEditChanged();
    bool writeImage(const QString &destination, bool atomicReplace);
    bool m_saving = false;

    QStringList m_files;
    quint64 m_directoryRequest = 0;
    quint64 m_metadataRequest = 0;
    QVariantList m_metadata;
    int m_index = -1;
    int m_rotation = 0;
    bool m_mirrored = false;
    QImage m_workingImage;
    QImage m_colorPreviewBase;
    QImage m_colorPreview;
    quint64 m_colorPreviewRevision = 0;
    qint64 m_colorPreviewKey = 0;
    qint64 m_originalImageKey = 0;
    QVector<QImage> m_undo;
    QVector<QImage> m_redo;
    QString m_previewPath;
    int m_previewRevision = 0;
    bool m_dirty = false;
    bool m_browseMode = false;
    bool m_browseLoading = false;
    QString m_browsePath;
    QDateTime m_browseModified;
    QVariantList m_browseEntries;
    bool m_browseHasImages = false;
    QString m_themeName;
    double m_windowOpacity = 1.0;
    QString m_iconTheme;
    QStringList m_iconThemes;
    bool m_thumbnailsVisible = true;
};

