#include "bridge/AppController.hpp"

#include "caronte/core/types.hpp"
#include "caronte/core/visual_defaults.hpp"

#include <QGuiApplication>
#include <QSettings>
#include <QStyleHints>
#include <QVariantMap>

namespace caronte::ui {

namespace {

std::optional<std::string> to_optional_std_string(const QString& value) {
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty()) {
        return std::nullopt;
    }
    return trimmed.toStdString();
}

} // namespace

AppController::AppController(Database& db, CaronteRepository& repo, QObject* parent)
    : QObject(parent), db_(db), repo_(repo) {
    // Cargar preferencias locales de tema (RUI-02)
    QSettings settings;
    const QString saved_theme = settings.value(QStringLiteral("ui/themeMode"), QStringLiteral("system")).toString();
    if (saved_theme == QStringLiteral("light") ||
        saved_theme == QStringLiteral("dark") ||
        saved_theme == QStringLiteral("system")) {
        theme_mode_ = saved_theme;
    }

    // Reaccionar en vivo si cambia el tema claro/oscuro del sistema operativo (RUI-02)
    if (auto* hints = QGuiApplication::styleHints()) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this]() {
            if (theme_mode_ == QStringLiteral("system")) {
                emit themeChanged();
            }
        });
    }

    // Exponer exactamente la paleta e iconos definidos en RF-01 (visual_defaults.hpp)
    for (const auto color : kDefaultColors) {
        default_colors_.push_back(QString::fromUtf8(color.data(), static_cast<qsizetype>(color.size())));
    }
    for (const auto icon : kDefaultAccountIcons) {
        default_account_icons_.push_back(QString::fromUtf8(icon.data(), static_cast<qsizetype>(icon.size())));
    }

    refreshUser();
    if (hasInitialUser()) {
        refreshAccounts();
    }
}

void AppController::setThemeMode(const QString& mode) {
    if (mode != QStringLiteral("system") &&
        mode != QStringLiteral("light") &&
        mode != QStringLiteral("dark")) {
        return;
    }
    if (theme_mode_ == mode) {
        return;
    }
    theme_mode_ = mode;
    QSettings settings;
    settings.setValue(QStringLiteral("ui/themeMode"), theme_mode_);
    emit themeChanged();
}

bool AppController::isDarkTheme() const {
    if (theme_mode_ == QStringLiteral("dark")) {
        return true;
    }
    if (theme_mode_ == QStringLiteral("light")) {
        return false;
    }
    if (const auto* hints = QGuiApplication::styleHints()) {
        return hints->colorScheme() == Qt::ColorScheme::Dark;
    }
    return false;
}

bool AppController::hasInitialUser() const {
    return db_.has_initial_user();
}

void AppController::setShowArchivedAccounts(bool show) {
    if (show_archived_accounts_ == show) {
        return;
    }
    show_archived_accounts_ = show;
    emit showArchivedAccountsChanged();
    if (hasInitialUser()) {
        refreshAccounts();
    }
}

void AppController::setShowNetWorth(bool show) {
    if (show_net_worth_ == show) {
        return;
    }
    show_net_worth_ = show;
    emit showNetWorthChanged();
}

QString AppController::setupInitialUser(const QString& name) {
    try {
        db_.setup_initial_user(name.toStdString());
        refreshUser();
        refreshAccounts();
        return {};
    } catch (const std::exception& ex) {
        return QString::fromUtf8(ex.what());
    }
}

QString AppController::createAccount(
    const QString& name,
    const QString& initialBalanceText,
    const QString& color,
    const QString& icon,
    const QString& notes
) {
    try {
        std::optional<Cents> initial_cents = std::nullopt;
        const QString trimmed_balance = initialBalanceText.trimmed();
        if (!trimmed_balance.isEmpty()) {
            const auto parsed = parse_eur_to_cents(trimmed_balance.toStdString());
            if (!parsed.has_value()) {
                return QStringLiteral("Saldo inicial inválido. Usa formato como 1500 o 1.250,50.");
            }
            initial_cents = *parsed;
        }

        repo_.create_account({
            .name = name.toStdString(),
            .initial_balance_cents = initial_cents,
            .color = to_optional_std_string(color),
            .icon = to_optional_std_string(icon),
            .notes = to_optional_std_string(notes)
        });
        refreshAccounts();
        return {};
    } catch (const std::exception& ex) {
        return QString::fromUtf8(ex.what());
    }
}

QString AppController::updateAccount(
    const QString& id,
    const QString& name,
    const QString& initialBalanceText,
    const QString& color,
    const QString& icon,
    const QString& notes
) {
    try {
        Cents initial_cents = 0;
        const QString trimmed_balance = initialBalanceText.trimmed();
        if (!trimmed_balance.isEmpty()) {
            const auto parsed = parse_eur_to_cents(trimmed_balance.toStdString());
            if (!parsed.has_value()) {
                return QStringLiteral("Saldo inicial inválido. Usa formato como 1500 o 1.250,50.");
            }
            initial_cents = *parsed;
        }

        repo_.update_account({
            .id = id.toStdString(),
            .name = name.toStdString(),
            .initial_balance_cents = initial_cents,
            .color = to_optional_std_string(color),
            .icon = to_optional_std_string(icon),
            .notes = to_optional_std_string(notes)
        });
        refreshAccounts();
        return {};
    } catch (const std::exception& ex) {
        return QString::fromUtf8(ex.what());
    }
}

QString AppController::setAccountArchived(const QString& id, bool archived) {
    try {
        repo_.set_account_archived(id.toStdString(), archived);
        refreshAccounts();
        return {};
    } catch (const std::exception& ex) {
        return QString::fromUtf8(ex.what());
    }
}

QString AppController::accountIconLabel(const QString& iconSlug) const {
    if (iconSlug == QStringLiteral("bank"))        return QStringLiteral("🏛️");
    if (iconSlug == QStringLiteral("wallet"))      return QStringLiteral("👛");
    if (iconSlug == QStringLiteral("piggy-bank"))  return QStringLiteral("🐷");
    if (iconSlug == QStringLiteral("credit-card")) return QStringLiteral("💳");
    if (iconSlug == QStringLiteral("coins"))       return QStringLiteral("🪙");
    if (iconSlug == QStringLiteral("landmark"))    return QStringLiteral("🏦");
    if (iconSlug == QStringLiteral("briefcase"))   return QStringLiteral("💼");
    if (iconSlug == QStringLiteral("vault"))       return QStringLiteral("🔐");
    return QStringLiteral("💰");
}

void AppController::refreshUser() {
    const auto user = db_.current_user();
    user_name_ = user.has_value() ? QString::fromStdString(user->name) : QString{};
    emit userChanged();
}

void AppController::refreshAccounts() {
    QVariantList list;
    for (const auto& acc : repo_.list_accounts(show_archived_accounts_)) {
        const Cents balance = repo_.get_account_balance(acc.id);
        QVariantMap item;
        item.insert(QStringLiteral("id"), QString::fromStdString(acc.id));
        item.insert(QStringLiteral("name"), QString::fromStdString(acc.name));
        item.insert(QStringLiteral("initialBalanceCents"), static_cast<qlonglong>(acc.initial_balance_cents));
        item.insert(QStringLiteral("initialBalanceInput"), QString::fromStdString(format_eur_input(acc.initial_balance_cents)));
        item.insert(QStringLiteral("balanceCents"), static_cast<qlonglong>(balance));
        item.insert(QStringLiteral("balanceText"), QString::fromStdString(format_eur(balance)));
        item.insert(QStringLiteral("color"), acc.color.has_value() ? QString::fromStdString(*acc.color) : QStringLiteral("#2563EB"));
        item.insert(QStringLiteral("icon"), acc.icon.has_value() ? QString::fromStdString(*acc.icon) : QStringLiteral("wallet"));
        item.insert(QStringLiteral("notes"), acc.notes.has_value() ? QString::fromStdString(*acc.notes) : QString{});
        item.insert(QStringLiteral("isArchived"), acc.is_archived);
        list.push_back(item);
    }

    accounts_ = std::move(list);
    active_net_worth_text_ = QString::fromStdString(format_eur(repo_.get_active_net_worth()));
    emit accountsChanged();
}

} // namespace caronte::ui
