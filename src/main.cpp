#include "viewercontroller.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QFileInfo>
#include <QQuickImageProvider>
#include <QPainter>

class ColorPreviewProvider final : public QQuickImageProvider
{
public:
    explicit ColorPreviewProvider(const ViewerController &viewer)
        : QQuickImageProvider(QQuickImageProvider::Image), m_viewer(viewer) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &) override
    {
        const auto image = m_viewer.colorPreviewImage(id);
        if (size) *size = image.size();
        return image;
    }

private:
    const ViewerController &m_viewer;
};

class ThemeIconProvider final : public QQuickImageProvider
{
public:
    ThemeIconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override
    {
        const QString name = id.section(QLatin1Char('?'), 0, 0);
        const QSize target = requested.isValid() ? requested : QSize(32, 32);
        QPixmap pixmap = QIcon::fromTheme(name).pixmap(target);
        if (pixmap.isNull()) {
            pixmap = QPixmap(target);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(QColor(QStringLiteral("#c1c0c0")), qMax(1.5, target.width() / 16.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const QRectF box(target.width() * 0.2, target.height() * 0.2, target.width() * 0.6, target.height() * 0.6);
            painter.drawRoundedRect(box, target.width() * 0.08, target.width() * 0.08);
        }
        if (size) *size = pixmap.size();
        return pixmap;
    }
};

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("Hewigkeyt"));
    QGuiApplication::setApplicationName(QStringLiteral("HyprMV"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/HyprMV/io.github.hewigkeyt.hyprmv.png")));
    const QString desktopId = QStringLiteral("io.github.hewigkeyt.hyprmv");
    if (!QStandardPaths::locate(QStandardPaths::ApplicationsLocation, desktopId + QStringLiteral(".desktop")).isEmpty())
        QGuiApplication::setDesktopFileName(desktopId);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    ViewerController viewer;
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider);
    engine.addImageProvider(QStringLiteral("color-preview"), new ColorPreviewProvider(viewer));
    engine.rootContext()->setContextProperty(QStringLiteral("viewer"), &viewer);
    engine.loadFromModule(QStringLiteral("HyprMV"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty()) return 1;

    const QStringList args = app.arguments().mid(1);
    if (args.size() == 1) viewer.open(args.first());
    else if (!args.isEmpty()) viewer.openMany(args);
    else viewer.openBrowse();
    return app.exec();
}

