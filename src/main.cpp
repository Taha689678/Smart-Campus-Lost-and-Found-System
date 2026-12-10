#include "services/CampusService.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QPalette>
#include <filesystem>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Smart Campus Lost and Found System");
    app.setOrganizationName("University DSA Project");

    QPalette palette = app.palette();
    palette.setColor(QPalette::PlaceholderText, QColor("#94A3B8"));
    app.setPalette(palette);

    // Load QSS stylesheet from embedded Qt resource
    QFile qssFile(":/theme.qss");
    if (qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qssFile.readAll()));
    }

    // Locate or create writable data/ folder alongside executable (or working directory)
    std::filesystem::path dataDir = std::filesystem::path(QCoreApplication::applicationDirPath().toStdString()) / "data";
    if (!std::filesystem::exists(dataDir) && std::filesystem::exists("data")) {
        dataDir = "data";
    }

    campus::services::CampusService service(dataDir.string());
    const auto initRes = service.initialize(true);

    campus::ui::MainWindow window(&service);
    window.show();

    if (!initRes.success) {
        QMessageBox::warning(&window, "Storage Notice", QString::fromStdString(initRes.message));
    }

    // Optional automated screenshot capture mode: --screenshot-dir <dir>
    const QStringList args = app.arguments();
    const int ssIdx = args.indexOf("--screenshot-dir");
    if (ssIdx >= 0 && ssIdx + 1 < args.size()) {
        const QString outDir = args.at(ssIdx + 1);
        QDir().mkpath(outDir);
        window.resize(1360, 860);
        app.processEvents();
        window.grab().save(outDir + "/01_login.png");

        window.loginAs("Admin", "Campus Administrator");
        app.processEvents();
        window.grab().save(outDir + "/02_dashboard.png");

        window.navigateTo(campus::ui::PageIndex::LostItems);
        app.processEvents();
        window.grab().save(outDir + "/03_lost_items.png");

        window.navigateTo(campus::ui::PageIndex::SearchMatches);
        app.processEvents();
        window.grab().save(outDir + "/04_smart_matches.png");

        window.navigateTo(campus::ui::PageIndex::AdminClaims);
        app.processEvents();
        window.grab().save(outDir + "/05_admin_fifo_claims.png");

        window.navigateTo(campus::ui::PageIndex::DsaLab);
        if (window.dsaLab()) {
            window.dsaLab()->selectTab(5); // AVL Tree with live height & balance factors
        }
        app.processEvents();
        window.grab().save(outDir + "/06_dsa_lab_avl.png");

        if (window.dsaLab()) {
            window.dsaLab()->selectTab(4); // BST view
        }
        app.processEvents();
        window.grab().save(outDir + "/07_dsa_lab_bst.png");
        return 0;
    }

    return app.exec();
}
