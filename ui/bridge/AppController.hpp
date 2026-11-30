#pragma once

#include "caronte/data/caronte_repository.hpp"
#include "caronte/data/database.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace caronte::ui {

// Puente C++ <-> QML (RNF-06): expone datos y acciones de caronte_core a las vistas Qt Quick.
class AppController : public QObject {
    Q_OBJECT

    // Tema claro / oscuro / sistema (RUI-02)
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY themeChanged)
    Q_PROPERTY(bool isDarkTheme READ isDarkTheme NOTIFY themeChanged)

    // Primer arranque con nombre de usuario sin login (RNF-03, RNF-05)
    Q_PROPERTY(bool hasInitialUser READ hasInitialUser NOTIFY userChanged)
    Q_PROPERTY(QString userName READ userName NOTIFY userChanged)

    // Gestion de cuentas y patrimonio total opcional (RF-01..RF-04, RN-01, RN-04, RF-19)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)
    Q_PROPERTY(bool showArchivedAccounts READ showArchivedAccounts WRITE setShowArchivedAccounts NOTIFY showArchivedAccountsChanged)
    Q_PROPERTY(bool showNetWorth READ showNetWorth WRITE setShowNetWorth NOTIFY showNetWorthChanged)
    Q_PROPERTY(QString activeNetWorthText READ activeNetWorthText NOTIFY accountsChanged)

    // Paleta e iconos de cuentas leidos directamente de caronte_core/visual_defaults.hpp (RF-01)
    Q_PROPERTY(QStringList defaultColors READ defaultColors CONSTANT)
    Q_PROPERTY(QStringList defaultAccountIcons READ defaultAccountIcons CONSTANT)

public:
    explicit AppController(Database& db, CaronteRepository& repo, QObject* parent = nullptr);

    [[nodiscard]] QString themeMode() const { return theme_mode_; }
    void setThemeMode(const QString& mode);
    [[nodiscard]] bool isDarkTheme() const;

    [[nodiscard]] bool hasInitialUser() const;
    [[nodiscard]] QString userName() const { return user_name_; }

    [[nodiscard]] QVariantList accounts() const { return accounts_; }
    [[nodiscard]] bool showArchivedAccounts() const { return show_archived_accounts_; }
    void setShowArchivedAccounts(bool show);

    [[nodiscard]] bool showNetWorth() const { return show_net_worth_; }
    void setShowNetWorth(bool show);
    [[nodiscard]] QString activeNetWorthText() const { return active_net_worth_text_; }

    [[nodiscard]] QStringList defaultColors() const { return default_colors_; }
    [[nodiscard]] QStringList defaultAccountIcons() const { return default_account_icons_; }

    // Acciones invocables desde QML (devuelven cadena vacia si OK, o mensaje de error en espanol)
    Q_INVOKABLE QString setupInitialUser(const QString& name);
    Q_INVOKABLE QString createAccount(
        const QString& name,
        const QString& initialBalanceText,
        const QString& color,
        const QString& icon,
        const QString& notes
    );
    Q_INVOKABLE QString updateAccount(
        const QString& id,
        const QString& name,
        const QString& initialBalanceText,
        const QString& color,
        const QString& icon,
        const QString& notes
    );
    Q_INVOKABLE QString setAccountArchived(const QString& id, bool archived);

    // Representacion visual corta y legible para el catalogo de iconos de RF-01
    Q_INVOKABLE QString accountIconLabel(const QString& iconSlug) const;

signals:
    void themeChanged();
    void userChanged();
    void accountsChanged();
    void showArchivedAccountsChanged();
    void showNetWorthChanged();

private:
    void refreshUser();
    void refreshAccounts();

    Database& db_;
    CaronteRepository& repo_;

    QString theme_mode_ = QStringLiteral("system");
    QString user_name_;
    QVariantList accounts_;
    bool show_archived_accounts_ = false;
    bool show_net_worth_ = false; // Oculto por defecto (RF-04, RF-19)
    QString active_net_worth_text_;
    QStringList default_colors_;
    QStringList default_account_icons_;
};

} // namespace caronte::ui
