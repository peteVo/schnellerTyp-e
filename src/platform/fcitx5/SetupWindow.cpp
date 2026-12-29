// SPDX-License-Identifier: MIT
#include "SetupWindow.hpp"

#include "Fcitx5Config.hpp"
#include "SettingsClient.hpp"
#include "SetupChecks.hpp"
#include "SetupRepair.hpp"
#include "app/NativeEngine.hpp"
#include "app/RetroQtPalette.hpp"
#include "app/Settings.hpp"
#include "app/TypingPreview.hpp"
#include "app/WorkbenchIcon.hpp"
#include "core/RuleEngineRegistry.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QEvent>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHeaderView>
#include <QIcon>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <exception>

namespace st::fcitx5 {
namespace {

const QString addonSource = QStringLiteral("schnellerTyp-e");
const QString rulesKey = QStringLiteral("ApplicationModes");

QString fromView(std::string_view text)
{
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

QLabel* paragraph(const QString& text = {})
{
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    label->setProperty("muted", true);
    return label;
}

QLabel* heading(const QString& text, int size = 17)
{
    auto* label = new QLabel(text);
    auto font = label->font();
    font.setPixelSize(size);
    font.setWeight(QFont::DemiBold);
    label->setFont(font);
    return label;
}

QString modeHelp(const QString& id)
{
    using Q = QObject;
    if (id == QStringLiteral("fr"))
        return Q::tr("French accents and explicit compose. Escape keeps the current word literal.");
    if (id == QStringLiteral("es"))
        return Q::tr("Spanish accents and explicit compose. Escape keeps the current word literal.");
    if (id == QStringLiteral("de"))
        return Q::tr("German umlauts and sharp S from ae, oe, ue and ss.");
    if (id == QStringLiteral("vi"))
        return Q::tr("Vietnamese with your chosen Telex or VNI keys.");
    if (id == QStringLiteral("auto"))
        return Q::tr("Vietnamese, English and German. Escape restores the current word.");
    if (id == QStringLiteral("auto-european"))
        return Q::tr("English, German, French and Spanish. Escape restores the current word.");
    if (id.isEmpty())
        return Q::tr("Choose a built-in mode to replace the saved profile.");
    return Q::tr("Mix both languages in the same text. Escape restores the current word.");
}

QString practiceSample(const QString& id, const QVariantMap& values)
{
    if (id == QStringLiteral("fr") || id == QStringLiteral("auto-fr-en"))
        return QStringLiteral("Bonjour, comment ca va? Je suis etudiant. ");
    if (id == QStringLiteral("es") || id == QStringLiteral("auto-es-en"))
        return QStringLiteral("Buenos dias! Manana tambien hablo espanol. ");
    if (id == QStringLiteral("de") || id == QStringLiteral("auto-de-en"))
        return QStringLiteral("Ich moechte coffee. Die Strasse ist offen. ");
    if (id == QStringLiteral("auto-european"))
        return QStringLiteral("Ich moechte coffee. Voici l'ecole. Manana we meet. ");
    if (values.value(QStringLiteral("Method")).toString() == QStringLiteral("VNI"))
        return QStringLiteral("Ho6m nay to6i 9e6n1 New York. ");
    return QStringLiteral("hoom nay tooi ddeens New York. ");
}

class SettingsWindow final : public QWidget {
public:
    SettingsWindow();

protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    enum Page { Typing, Preferences, Applications, Setup };

    struct PageLayout { QVBoxLayout* content; QVBoxLayout* footer; };
    PageLayout page(const QString& label);
    void updateAppearance();
    void updateIcons(QColor ink, QColor selected);
    void buildTyping();
    void buildPreferences();
    void buildApplications();
    void buildSetup();
    void refresh();
    bool apply(const QVariantMap& patch);
    void updateCurrent();
    void updatePreview();
    void editPractice(KeyKind command);
    void loadSample();
    void renderSetup();
    void setMessage(const QString& text);
    void populateModes(QComboBox& combo, bool application) const;
    QVariantMap preferencePatch() const;
    void loadPreferences();
    void addApplication(const QString& program, const QString& mode);
    void labelApplicationMode(int row);
    bool hasApplicationDraft() const;
    void loadApplications();
    void saveApplications();
    void updateDraftActions();

    Settings presentation_;
    SettingsSnapshot settings_;
    QVariantMap preferenceBase_;
    QVariant applicationBase_;
    SetupReport setupReport_;
    SetupRepair repair_;
    QString previousApp_;
    QString loadedSample_;
    QMap<QString, QWidget*> preferences_;
    bool applicationsDirty_ = false;
    bool rulesReadable_ = false;
    bool loading_ = false;

    QTabWidget* tabs_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* message_ = nullptr;
    QComboBox* source_ = nullptr;
    QPushButton* switchSource_ = nullptr;
    QPushButton* addSource_ = nullptr;
    QCheckBox* enabled_ = nullptr;
    QComboBox* mode_ = nullptr;
    QLabel* modeHelp_ = nullptr;
    QPlainTextEdit* raw_ = nullptr;
    QPlainTextEdit* preview_ = nullptr;
    TypingPreview practice_;
    QPushButton* literal_ = nullptr;
    QPushButton* undo_ = nullptr;
    QLabel* practiceHelp_ = nullptr;
    QLabel* previewLimit_ = nullptr;
    QPushButton* savePreferences_ = nullptr;
    QPushButton* reloadPreferences_ = nullptr;
    QTableWidget* applications_ = nullptr;
    QLabel* applicationHelp_ = nullptr;
    QPushButton* addApp_ = nullptr;
    QPushButton* previousAppButton_ = nullptr;
    QPushButton* removeApp_ = nullptr;
    QPushButton* saveApps_ = nullptr;
    QPushButton* reloadApps_ = nullptr;
    QLabel* setupStatus_ = nullptr;
    QTreeWidget* checks_ = nullptr;
    QLabel* checkDetail_ = nullptr;
};

SettingsWindow::SettingsWindow()
{
    setObjectName(QStringLiteral("settingsWindow"));
    setWindowTitle(tr("schnellerTyp-e"));
    setMinimumSize(640, 560);
    resize(820, 740);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 21, 24, 16);
    root->setSpacing(13);
    auto* header = new QHBoxLayout;
    header->addWidget(heading(tr("schnellerTyp-e"), 23));
    header->addStretch();
    enabled_ = new QCheckBox(tr("Typing assistance"));
    enabled_->setObjectName(QStringLiteral("typingAssistance"));
    header->addWidget(enabled_);
    root->addLayout(header);

    auto* sourceRow = new QHBoxLayout;
    source_ = new QComboBox;
    source_->setObjectName(QStringLiteral("inputSource"));
    source_->setPlaceholderText(tr("Choose an input source"));
    auto* sourceLabel = new QLabel(tr("Input source"));
    sourceLabel->setBuddy(source_);
    sourceRow->addWidget(sourceLabel);
    sourceRow->addWidget(source_, 1);
    switchSource_ = new QPushButton(tr("Switch source"));
    switchSource_->setObjectName(QStringLiteral("switchInputSource"));
    connect(switchSource_, &QPushButton::clicked, this, [this] {
        const auto error = selectInputSource(source_->currentData().toString());
        refresh();
        setMessage(error.isEmpty() ? tr("Input source switched.") : error);
    });
    sourceRow->addWidget(switchSource_);
    addSource_ = new QPushButton(tr("Add schnellerTyp-e"));
    connect(addSource_, &QPushButton::clicked, this, [this] {
        const auto error = addTypingSource();
        refresh();
        if (error.isEmpty()) {
            source_->setCurrentIndex(source_->findData(addonSource));
            setMessage(tr("Source added. Choose Switch source to start typing."));
        } else {
            setMessage(error);
        }
    });
    sourceRow->addWidget(addSource_);
    root->addLayout(sourceRow);
    status_ = paragraph();
    status_->setObjectName(QStringLiteral("inputSourceStatus"));
    status_->setAccessibleName(tr("Fcitx status"));
    root->addWidget(status_);

    tabs_ = new QTabWidget;
    tabs_->setObjectName(QStringLiteral("settingsTabs"));
    root->addWidget(tabs_, 1);
    buildTyping();
    buildPreferences();
    buildApplications();
    buildSetup();
    message_ = paragraph();
    message_->setObjectName(QStringLiteral("settingsMessage"));
    message_->setMinimumHeight(message_->fontMetrics().height() + 2);
    root->addWidget(message_);

    connect(enabled_, &QCheckBox::toggled, this, [this](bool on) {
        if (!loading_)
            apply({{QStringLiteral("Enabled"), on ? QStringLiteral("True") : QStringLiteral("False")}});
    });
    connect(source_, &QComboBox::currentIndexChanged, this, [this] {
        switchSource_->setEnabled(source_->currentIndex() >= 0
            && source_->currentData().toString() != settings_.currentSource);
    });
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
        setMessage({});
        if (index == Setup)
            renderSetup();
    });
    for (int index = 0; index < tabs_->count(); ++index) {
        auto* shortcut = new QShortcut(QKeySequence(Qt::CTRL | (Qt::Key_1 + index)), this);
        connect(shortcut, &QShortcut::activated, this, [this, index] { tabs_->setCurrentIndex(index); });
    }
    connect(new QShortcut(QKeySequence::Close, this), &QShortcut::activated, this, &QWidget::close);

    updateAppearance();
    previousApp_ = lastApplicationId();
    refresh();
}

void SettingsWindow::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::ApplicationPaletteChange)
        updateAppearance();
}

void SettingsWindow::updateIcons(QColor ink, QColor selected)
{
    const auto setIcon = [&](Page page, QStringView route) {
        QIcon icon;
        for (int size : {16, 20, 24, 32}) {
            const auto normal = QPixmap::fromImage(retro::workbenchIcon(route, ink, size));
            const auto active = QPixmap::fromImage(retro::workbenchIcon(route, selected, size));
            icon.addPixmap(normal, QIcon::Normal, QIcon::Off);
            icon.addPixmap(active, QIcon::Normal, QIcon::On);
            icon.addPixmap(active, QIcon::Selected, QIcon::On);
        }
        tabs_->setTabIcon(page, icon);
    };
    setIcon(Typing, u"typing");
    setIcon(Preferences, u"preferences");
    setIcon(Applications, u"applications");
    setIcon(Setup, u"setup");
}

void SettingsWindow::updateAppearance()
{
    const auto choice = presentation_.appearance();
    const auto system = QApplication::palette();
    // Replacing an active Qt stylesheet restores the palette it saved on
    // installation. Remove it before installing the new theme's palette.
    setStyleSheet({});
    if (choice == QStringLiteral("system-colors")) {
        setPalette(QPalette{});
        updateIcons(system.color(QPalette::WindowText), system.color(QPalette::WindowText));
        return;
    }
    const auto& theme = retro::resolve(choice, system);
    setPalette(retro::widgetPalette(system, theme));
    updateIcons(QColor(theme.ink), QColor(theme.onSelect));
    setStyleSheet(QStringLiteral(R"STYLE(
        QWidget#settingsWindow, QWidget[settingsPage="true"], QScrollArea { background: %1; }
        QWidget[settingsFooter="true"] { border-top: 1px solid %4; }
        QLabel, QCheckBox, QTabBar::tab, QPushButton, QComboBox, QLineEdit,
        QPlainTextEdit, QTableWidget, QTreeWidget, QHeaderView::section { color: %11; }
        QLabel[muted="true"], QCheckBox:disabled, QPushButton:disabled, QComboBox:disabled,
        QLineEdit:disabled, QPlainTextEdit:disabled { color: %5; }
        QTabWidget::pane { border: 1px solid %4; }
        QTabBar::tab { background: %3; border: 1px solid %4; padding: 8px 8px; margin-right: 4px; }
        QTabBar::tab:selected { background: %6; color: %7; }
        QTabBar::tab:!selected:hover { background: %2; }
        QPushButton, QComboBox { background: %3; }
        QLineEdit, QPlainTextEdit, QTableWidget, QTreeWidget { background: %8; }
        QTableWidget, QTreeWidget { alternate-background-color: %9; }
        QPushButton, QComboBox, QLineEdit, QPlainTextEdit, QTableWidget, QTreeWidget {
            border: 1px solid %4; border-radius: 0;
        }
        QPushButton { padding: 6px 12px; min-height: 20px; }
        QComboBox, QLineEdit { padding: 5px 8px; min-height: 22px; }
        QComboBox { padding-right: 22px; }
        QPushButton:hover:enabled, QComboBox:hover:enabled { background: %2; }
        QPushButton:pressed { background: %8; }
        QPushButton:focus, QComboBox:focus, QLineEdit:focus, QPlainTextEdit:focus,
        QTableWidget:focus, QTreeWidget:focus, QTabBar::tab:focus { border-color: %10; }
        QPlainTextEdit { padding: 8px; }
        QPlainTextEdit[typingResult="true"] { background: %9; }
        QHeaderView::section { border: none; border-bottom: 1px solid %4; padding: 6px; background: %3; }
        QTreeWidget::item:selected, QTableWidget::item:selected { background: %6; color: %7; }
    )STYLE").arg(QString::fromLatin1(theme.canvas), QString::fromLatin1(theme.panel),
                 QString::fromLatin1(theme.raised), QString::fromLatin1(theme.border),
                 QString::fromLatin1(theme.muted), QString::fromLatin1(theme.select),
                 QString::fromLatin1(theme.onSelect), QString::fromLatin1(theme.field))
            .arg(QString::fromLatin1(theme.output), QString::fromLatin1(theme.focus),
                 QString::fromLatin1(theme.ink)));
}

SettingsWindow::PageLayout SettingsWindow::page(const QString& label)
{
    auto* container = new QWidget;
    container->setProperty("settingsPage", true);
    auto* outer = new QVBoxLayout(container);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget;
    content->setProperty("settingsPage", true);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(18, 15, 18, 15);
    layout->setSpacing(11);
    scroll->setWidget(content);
    outer->addWidget(scroll, 1);
    auto* bottom = new QWidget;
    bottom->setProperty("settingsFooter", true);
    auto* footer = new QVBoxLayout(bottom);
    footer->setContentsMargins(18, 8, 18, 8);
    footer->setSpacing(6);
    outer->addWidget(bottom);
    tabs_->addTab(container, label);
    return {layout, footer};
}

void SettingsWindow::populateModes(QComboBox& combo, bool application) const
{
    if (application)
        combo.addItem(tr("Literal input"), QStringLiteral("literal"));
    auto& registry = RuleEngineRegistry::instance();
    registry.registerBuiltins();
    for (const auto& descriptor : registry.descriptors()) {
        const auto mode = modeFromId(descriptor.id);
        if (mode == Mode::KeepSaved)
            continue;
        const auto label = fromView(descriptor.displayName);
        if (application) {
            combo.addItem(label, fromView(descriptor.id));
        } else {
            combo.addItem(label, QString::fromUtf8(ModeToString(mode)));
            combo.setItemData(combo.count() - 1, fromView(descriptor.id), Qt::UserRole + 1);
        }
    }
}

void SettingsWindow::buildTyping()
{
    const auto [layout, footer] = page(tr("Typing"));
    auto* row = new QHBoxLayout;
    mode_ = new QComboBox;
    mode_->setObjectName(QStringLiteral("typingMode"));
    populateModes(*mode_, false);
    auto* label = new QLabel(tr("Typing mode"));
    label->setBuddy(mode_);
    row->addWidget(label);
    row->addWidget(mode_, 1);
    layout->addLayout(row);
    modeHelp_ = paragraph();
    layout->addWidget(modeHelp_);

    auto* previewRow = new QHBoxLayout;
    previewRow->addWidget(heading(tr("Practice")));
    previewRow->addStretch();
    literal_ = new QPushButton(tr("Keep literal"));
    literal_->setObjectName(QStringLiteral("literalPracticeWord"));
    connect(literal_, &QPushButton::clicked, this, [this] { editPractice(KeyKind::Escape); });
    previewRow->addWidget(literal_);
    undo_ = new QPushButton(tr("Undo edit"));
    undo_->setObjectName(QStringLiteral("undoPracticeEdit"));
    connect(undo_, &QPushButton::clicked, this, [this] { editPractice(KeyKind::UndoComposition); });
    previewRow->addWidget(undo_);
    auto* example = new QPushButton(tr("Load example"));
    example->setObjectName(QStringLiteral("loadPracticeSample"));
    connect(example, &QPushButton::clicked, this, &SettingsWindow::loadSample);
    previewRow->addWidget(example);
    layout->addLayout(previewRow);

    raw_ = new QPlainTextEdit;
    raw_->setObjectName(QStringLiteral("practiceInput"));
    raw_->setAttribute(Qt::WA_InputMethodEnabled, false);
    raw_->setTabChangesFocus(true);
    raw_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    raw_->setAccessibleName(tr("Raw keys"));
    raw_->setPlaceholderText(tr("Type raw keys to try this mode"));
    raw_->setMinimumHeight(100);
    raw_->setMaximumHeight(150);
    raw_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    preview_ = new QPlainTextEdit;
    preview_->setObjectName(QStringLiteral("practiceResult"));
    preview_->setReadOnly(true);
    preview_->setTabChangesFocus(true);
    preview_->setFont(raw_->font());
    preview_->setAccessibleName(tr("Typing preview result"));
    preview_->setProperty("typingResult", true);
    preview_->setMinimumHeight(100);
    preview_->setMaximumHeight(150);
    preview_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* practice = new QGridLayout;
    practice->setHorizontalSpacing(12);
    practice->setVerticalSpacing(6);
    practice->setColumnStretch(0, 1);
    practice->setColumnStretch(1, 1);
    practice->setRowStretch(1, 1);
    auto* rawLabel = new QLabel(tr("Raw keys"));
    rawLabel->setBuddy(raw_);
    practice->addWidget(rawLabel, 0, 0);
    practice->addWidget(new QLabel(tr("Result")), 0, 1);
    practice->addWidget(raw_, 1, 0);
    practice->addWidget(preview_, 1, 1);
    layout->addLayout(practice);
    previewLimit_ = paragraph(tr("Preview is limited to the beginning of this text."));
    previewLimit_->setObjectName(QStringLiteral("practiceLimit"));
    layout->addWidget(previewLimit_);
    layout->addStretch();
    practiceHelp_ = paragraph();
    footer->addWidget(practiceHelp_);
    raw_->setToolTip(tr("Practice replays raw keys. In an Automatic profile, use Ctrl+Alt+L to remember a literal word or Ctrl+Alt+V to force Vietnamese when available."));
    connect(raw_, &QPlainTextEdit::textChanged, this, &SettingsWindow::updatePreview);
    connect(mode_, &QComboBox::activated, this, [this] {
        const auto value = mode_->currentData().toString();
        if (value != QStringLiteral("Unsupported"))
            apply({{QStringLiteral("Mode"), value}});
    });
}

void SettingsWindow::buildPreferences()
{
    const auto [layout, footer] = page(tr("Preferences"));
    const auto pane = [&](const QString& name) {
        auto* widget = new QWidget;
        auto* form = new QFormLayout(widget);
        form->setContentsMargins(0, 0, 0, 0);
        form->setLabelAlignment(Qt::AlignLeft);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        form->setVerticalSpacing(9);
        form->addRow(heading(name));
        return widget;
    };
    const auto flag = [&](QWidget* widget, const char* key, const QString& label) {
        auto* field = new QCheckBox(label);
        field->setObjectName(QString::fromLatin1(key));
        qobject_cast<QFormLayout*>(widget->layout())->addRow(field);
        preferences_.insert(QString::fromLatin1(key), field);
        connect(field, &QCheckBox::toggled, this, &SettingsWindow::updateDraftActions);
    };
    const auto choice = [&](QWidget* widget, const char* key, const QString& label, const QStringList& choices) {
        auto* field = new QComboBox;
        field->setObjectName(QString::fromLatin1(key));
        field->addItems(choices);
        auto* title = new QLabel(label);
        title->setBuddy(field);
        qobject_cast<QFormLayout*>(widget->layout())->addRow(title, field);
        preferences_.insert(QString::fromLatin1(key), field);
        connect(field, &QComboBox::currentIndexChanged, this, &SettingsWindow::updateDraftActions);
    };
    auto* languageTabs = new QTabWidget;
    auto* vi = pane(tr("Vietnamese"));
    choice(vi, "Method", tr("Input method"), {QStringLiteral("Telex"), QStringLiteral("VNI")});
    flag(vi, "ModernTone", tr("Modern tone placement"));
    flag(vi, "SpellCheck", tr("Check Vietnamese spelling"));
    flag(vi, "AutoRestore", tr("Restore invalid words"));
    languageTabs->addTab(vi, tr("Vietnamese"));
    auto* de = pane(tr("German"));
    flag(de, "Umlauts", tr("Compose umlauts from ae, oe and ue"));
    flag(de, "SharpS", tr("Compose sharp S from ss"));
    flag(de, "CapitalSharpS", tr("Use capital sharp S"));
    flag(de, "DoubleKeyRevert", tr("Undo with a repeated key"));
    flag(de, "UseExceptions", tr("Use spelling exceptions"));
    languageTabs->addTab(de, tr("German"));
    auto* fr = pane(tr("Standalone French"));
    auto* es = pane(tr("Standalone Spanish"));
    const QStringList prefixes{QStringLiteral("Backtick"), QStringLiteral("Tilde")};
    flag(fr, "FrenchRestoreAccents", tr("Restore accents"));
    choice(fr, "FrenchComposePrefix", tr("Compose prefix"), prefixes);
    flag(es, "SpanishRestoreAccents", tr("Restore accents"));
    choice(es, "SpanishComposePrefix", tr("Compose prefix"), prefixes);
    languageTabs->addTab(fr, tr("French"));
    languageTabs->addTab(es, tr("Spanish"));

    // Give each tab the same inset and leave the controls anchored at the top.
    for (int i = 0; i < languageTabs->count(); ++i)
        languageTabs->widget(i)->layout()->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(languageTabs);
    layout->addWidget(heading(tr("Keep words literal")));
    auto* literals = new QPlainTextEdit;
    literals->setObjectName(QStringLiteral("LiteralWords"));
    literals->setAccessibleName(tr("Personal literal words for Automatic modes"));
    literals->setAttribute(Qt::WA_InputMethodEnabled, false);
    literals->setPlaceholderText(tr("One word per line, or separated by commas"));
    literals->setMinimumHeight(81);
    literals->setMaximumHeight(136);
    literals->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    preferences_.insert(QStringLiteral("LiteralWords"), literals);
    layout->addWidget(literals);

    auto* appearance = new QComboBox;
    appearance->setObjectName(QStringLiteral("appearancePicker"));
    appearance->addItem(tr("System"), QStringLiteral("system"));
    appearance->addItem(tr("Retro Light"), QStringLiteral("retro-light"));
    appearance->addItem(tr("Retro Dark"), QStringLiteral("retro-dark"));
    appearance->addItem(tr("System colors"), QStringLiteral("system-colors"));
    appearance->setAccessibleDescription(tr("Choose System colors to use your accessibility palette."));
    appearance->setCurrentIndex(appearance->findData(presentation_.appearance()));
    auto* appearanceLabel = new QLabel(tr("Appearance"));
    appearanceLabel->setBuddy(appearance);
    auto* appearanceRow = new QFormLayout;
    appearanceRow->addRow(appearanceLabel, appearance);
    layout->addLayout(appearanceRow);
    connect(appearance, &QComboBox::activated, this, [this, appearance](int index) {
        if (presentation_.setAppearance(appearance->itemData(index).toString())) {
            updateAppearance();
        } else {
            appearance->setCurrentIndex(appearance->findData(presentation_.appearance()));
            setMessage(tr("Could not save appearance."));
        }
    });
    layout->addStretch();
    connect(literals, &QPlainTextEdit::textChanged, this, &SettingsWindow::updateDraftActions);

    auto* actions = new QHBoxLayout;
    savePreferences_ = new QPushButton(tr("Apply preferences"));
    savePreferences_->setObjectName(QStringLiteral("applyPreferences"));
    reloadPreferences_ = new QPushButton(tr("Reset draft"));
    reloadPreferences_->setObjectName(QStringLiteral("resetPreferencesDraft"));
    actions->addWidget(savePreferences_);
    actions->addWidget(reloadPreferences_);
    actions->addStretch();
    footer->addLayout(actions);
    connect(savePreferences_, &QPushButton::clicked, this, [this] {
        if (apply(preferencePatch()))
            loadPreferences();
    });
    connect(reloadPreferences_, &QPushButton::clicked, this, &SettingsWindow::loadPreferences);
}

void SettingsWindow::buildApplications()
{
    const auto [layout, footer] = page(tr("Applications"));
    layout->addWidget(heading(tr("Application overrides")));
    applicationHelp_ = paragraph(tr("Connect to Fcitx to view application rules."));
    applicationHelp_->setObjectName(QStringLiteral("applicationHelp"));
    layout->addWidget(applicationHelp_);
    applications_ = new QTableWidget(0, 2);
    applications_->setObjectName(QStringLiteral("applicationRules"));
    applications_->setAccessibleName(tr("Per-application typing modes"));
    applications_->setHorizontalHeaderLabels({tr("Application ID"), tr("Typing mode")});
    applications_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    applications_->verticalHeader()->hide();
    applications_->verticalHeader()->setDefaultSectionSize(38);
    applications_->setSelectionBehavior(QAbstractItemView::SelectRows);
    applications_->setSelectionMode(QAbstractItemView::SingleSelection);
    applications_->setMinimumHeight(120);
    applications_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(applications_, 1);

    auto* edit = new QHBoxLayout;
    addApp_ = new QPushButton(tr("Add rule"));
    addApp_->setObjectName(QStringLiteral("addApplicationRule"));
    previousAppButton_ = new QPushButton(tr("Use previous app"));
    removeApp_ = new QPushButton(tr("Remove rule"));
    edit->addWidget(addApp_);
    edit->addWidget(previousAppButton_);
    edit->addWidget(removeApp_);
    edit->addStretch();
    footer->addLayout(edit);
    auto* save = new QHBoxLayout;
    saveApps_ = new QPushButton(tr("Save application rules"));
    saveApps_->setObjectName(QStringLiteral("saveApplicationRules"));
    reloadApps_ = new QPushButton(tr("Reset draft"));
    save->addWidget(saveApps_);
    save->addWidget(reloadApps_);
    save->addStretch();
    footer->addLayout(save);

    connect(addApp_, &QPushButton::clicked, this, [this] { addApplication({}, QStringLiteral("literal")); });
    connect(previousAppButton_, &QPushButton::clicked, this, [this] {
        for (int row = 0; row < applications_->rowCount(); ++row) {
            if (applications_->item(row, 0)->text() == previousApp_) {
                applications_->selectRow(row);
                return;
            }
        }
        addApplication(previousApp_, QStringLiteral("literal"));
    });
    connect(removeApp_, &QPushButton::clicked, this, [this] {
        const auto row = applications_->currentRow();
        if (row >= 0) {
            applications_->removeRow(row);
            applicationsDirty_ = true;
            updateDraftActions();
        }
    });
    connect(applications_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item) {
        labelApplicationMode(item->row());
        if (!loading_) {
            applicationsDirty_ = true;
            updateDraftActions();
        }
    });
    connect(applications_, &QTableWidget::itemSelectionChanged, this, &SettingsWindow::updateDraftActions);
    connect(saveApps_, &QPushButton::clicked, this, &SettingsWindow::saveApplications);
    connect(reloadApps_, &QPushButton::clicked, this, [this] { applicationsDirty_ = false; refresh(); });
}

void SettingsWindow::buildSetup()
{
    const auto [layout, footer] = page(tr("Setup"));
    layout->addWidget(heading(tr("Status & Setup")));
    setupStatus_ = paragraph();
    layout->addWidget(setupStatus_);
    checks_ = new QTreeWidget;
    checks_->setObjectName(QStringLiteral("setupChecks"));
    checks_->setAccessibleName(tr("Setup checks"));
    checks_->setHeaderLabels({tr("Check"), tr("Result")});
    checks_->setRootIsDecorated(false);
    checks_->setAlternatingRowColors(true);
    checks_->setMinimumHeight(200);
    checks_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    checks_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    checks_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    checks_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    layout->addWidget(checks_, 1);
    checkDetail_ = paragraph();
    checkDetail_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(checkDetail_);
    connect(checks_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item, QTreeWidgetItem*) {
        checkDetail_->setText(item ? item->data(0, Qt::UserRole).toString() : QString());
    });

    auto* actions = new QHBoxLayout;
    auto* check = new QPushButton(tr("Check again"));
    auto* fcitx = new QPushButton(tr("Fcitx settings"));
    auto* repair = new QPushButton(tr("Repair setup files"));
    repair->setObjectName(QStringLiteral("repairSetup"));
    auto* undoRepair = new QPushButton(tr("Undo repair"));
    undoRepair->setObjectName(QStringLiteral("undoSetupRepair"));
    undoRepair->setEnabled(false);
    for (auto* button : {check, fcitx, repair})
        actions->addWidget(button);
    actions->addStretch();
    footer->addLayout(actions);
    auto* exportButton = new QPushButton(tr("Export diagnostic report…"));
    auto* reportRow = new QHBoxLayout;
    reportRow->addWidget(exportButton);
    reportRow->addWidget(undoRepair);
    reportRow->addStretch();
    footer->addLayout(reportRow);
    exportButton->setAccessibleDescription(tr("Exports versions and check results. Personal words, app IDs and typed text stay private."));

    connect(check, &QPushButton::clicked, this, [this] { refresh(); renderSetup(); });
    connect(fcitx, &QPushButton::clicked, this, [this] {
        if (!QProcess::startDetached(QStringLiteral("fcitx5-configtool"), {}))
            setMessage(tr("Could not open Fcitx settings. Install the Fcitx configuration tool."));
    });
    connect(repair, &QPushButton::clicked, this, [this, undoRepair] {
        if (QMessageBox::question(this, tr("Repair setup files"),
                tr("Set GTK_IM_MODULE and QT_IM_MODULE to fcitx in environment.d/20-schnellertype.conf?\n\n"
                   "In chromium-flags.conf, replace conflicting Wayland and toolkit flags with "
                   "--ozone-platform=x11 and --gtk-version=4.\n\n"
                   "Changed files get .bak copies. You can undo the last repair until this window closes. "
                   "No services will restart."), QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel)
            != QMessageBox::Yes)
            return;
        QString message;
        repair_.apply(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), message);
        undoRepair->setEnabled(repair_.canUndo());
        renderSetup();
        setMessage(message);
    });
    connect(undoRepair, &QPushButton::clicked, this, [this, undoRepair] {
        if (QMessageBox::question(this, tr("Undo repair"),
                tr("Restore the previous setup files and remove files created by the last repair? "
                   "Undo stops if a file or backup has changed."),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
            return;
        QString message;
        repair_.undo(message);
        undoRepair->setEnabled(repair_.canUndo());
        renderSetup();
        setMessage(message);
    });
    connect(exportButton, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getSaveFileName(this, tr("Export diagnostic report"),
            QStringLiteral("schnellertype-diagnostics.json"), tr("JSON (*.json)"));
        if (path.isEmpty())
            return;
        QSaveFile file(path);
        const auto bytes = QJsonDocument(setupReport_.toJson()).toJson(QJsonDocument::Indented);
        const bool saved = file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
        setMessage(saved ? tr("Diagnostic report saved.") : tr("Could not save report. Choose a writable location."));
    });
}

void SettingsWindow::refresh()
{
    const bool preferencesDirty = !preferencePatch().isEmpty();
    settings_ = readTypingSettings();
    updateCurrent();
    if (!settings_.values.isEmpty()) {
        if (!preferencesDirty)
            loadPreferences();
        if (!hasApplicationDraft())
            loadApplications();
    }
    updateDraftActions();
    const auto priorSample = loadedSample_;
    loadedSample_ = practiceSample(mode_->currentData(Qt::UserRole + 1).toString(), settings_.values);
    if (raw_->toPlainText() == priorSample)
        raw_->setPlainText(loadedSample_);
    else
        updatePreview();
}

bool SettingsWindow::apply(const QVariantMap& patch)
{
    if (patch.isEmpty())
        return true;
    const auto error = applyTypingSettings(patch);
    refresh();
    setMessage(error.isEmpty() ? tr("Saved to Fcitx.") : error);
    return error.isEmpty();
}

void SettingsWindow::updateCurrent()
{
    loading_ = true;
    const QSignalBlocker sourceSignals(source_);
    const QSignalBlocker modeSignals(mode_);
    const bool available = !settings_.values.isEmpty();
    source_->clear();
    int selected = -1;
    QString currentLabel;
    for (const auto& source : settings_.sources) {
        const auto label = source.id == QStringLiteral("keyboard-us") ? tr("English (US)") : source.label;
        source_->addItem(label, source.id);
        if (source.id == settings_.currentSource) {
            currentLabel = label;
            selected = source_->count() - 1;
        }
    }
    source_->setCurrentIndex(selected);
    source_->setEnabled(source_->count() > 0);
    switchSource_->setEnabled(false);
    addSource_->setVisible(available && source_->count() > 0 && source_->findData(addonSource) < 0);

    enabled_->setChecked(available && settings_.values.value(QStringLiteral("Enabled"), true).toBool());
    enabled_->setEnabled(available);
    mode_->setEnabled(available);
    if (const auto previous = mode_->findData(QStringLiteral("Unsupported")); previous >= 0)
        mode_->removeItem(previous);
    const auto mode = settings_.values.value(QStringLiteral("Mode"), QStringLiteral("Automatic")).toString();
    int index = mode_->findData(mode);
    if (index < 0) {
        mode_->addItem(tr("Existing saved profile"), QStringLiteral("Unsupported"));
        mode_->setItemData(mode_->count() - 1, Settings{}.languageId(), Qt::UserRole + 1);
        index = mode_->count() - 1;
    }
    mode_->setCurrentIndex(index);
    modeHelp_->setText(modeHelp(mode_->currentData(Qt::UserRole + 1).toString()));

    if (!settings_.error.isEmpty())
        status_->setText(settings_.error);
    else if (settings_.currentSource == addonSource)
        status_->setText(enabled_->isChecked() ? tr("schnellerTyp-e is selected in Fcitx.") : tr("Typing assistance is paused."));
    else if (!currentLabel.isEmpty())
        status_->setText(tr("Active input source · %1").arg(currentLabel));
    else
        status_->setText(tr("Focus a text field for Fcitx to report the active input source."));
    loading_ = false;
}

void SettingsWindow::updatePreview()
{
    // The shared replay bounds engine work without changing the draft,
    // splitting a surrogate pair or moving the editor's selection.
    const auto raw = raw_->toPlainText();
    previewLimit_->setVisible(raw.size() > MaxTypingPreviewLength);
    try {
        preview_->setPlainText(practice_.replay(raw, loadNativeEngine()));
    } catch (const std::exception&) {
        preview_->setPlainText(practice_.replay(raw, nullptr));
        setMessage(tr("Could not load the saved typing engine for practice."));
    }
    const auto supportsEdits = practice_.supportsEdits();
    for (auto* button : {literal_, undo_}) {
        button->setVisible(supportsEdits);
        button->setEnabled(!raw.isEmpty() && raw.size() <= MaxTypingPreviewLength);
    }
    practiceHelp_->setText(supportsEdits
        ? tr("Keep literal (Escape) and Undo edit (Ctrl+Alt+Z) affect the last word in the result. Editing the raw keys starts a fresh replay.")
        : tr("Literal and undo commands are unavailable in this preview. Edit the raw keys to change the result."));
}

void SettingsWindow::editPractice(KeyKind command)
{
    const auto result = practice_.edit(command);
    if (!result) {
        practiceHelp_->setText(tr("No active edit at the end of the text."));
        return;
    }
    preview_->setPlainText(*result);
    practiceHelp_->setText(command == KeyKind::Escape
        ? tr("Kept the last word literal.") : tr("Undid the last composition edit."));
}

void SettingsWindow::loadSample()
{
    const auto draft = raw_->toPlainText();
    if (draft == loadedSample_)
        return;
    if (!draft.isEmpty() && QMessageBox::question(this, tr("Replace practice text?"),
            tr("Loading the example replaces the text you entered."),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    raw_->setPlainText(loadedSample_);
}

QVariantMap SettingsWindow::preferencePatch() const
{
    QVariantMap patch;
    if (preferenceBase_.isEmpty())
        return patch;
    for (auto it = preferences_.cbegin(); it != preferences_.cend(); ++it) {
        QString value;
        if (auto* flag = qobject_cast<QCheckBox*>(it.value()))
            value = flag->isChecked() ? QStringLiteral("True") : QStringLiteral("False");
        else if (auto* combo = qobject_cast<QComboBox*>(it.value()))
            value = combo->currentText();
        else
            value = qobject_cast<QPlainTextEdit*>(it.value())->toPlainText();
        if (preferenceBase_.contains(it.key()) && preferenceBase_.value(it.key()).toString() != value)
            patch.insert(it.key(), value);
    }
    return patch;
}

void SettingsWindow::loadPreferences()
{
    loading_ = true;
    preferenceBase_ = settings_.values;
    for (auto it = preferences_.cbegin(); it != preferences_.cend(); ++it) {
        const auto value = settings_.values.value(it.key());
        if (auto* flag = qobject_cast<QCheckBox*>(it.value()))
            flag->setChecked(value.toBool());
        else if (auto* combo = qobject_cast<QComboBox*>(it.value()))
            combo->setCurrentText(value.toString());
        else
            qobject_cast<QPlainTextEdit*>(it.value())->setPlainText(value.toString());
    }
    loading_ = false;
    updateDraftActions();
}

void SettingsWindow::labelApplicationMode(int row)
{
    // Insertion emits itemChanged before the picker is installed.
    if (auto* picker = applications_->cellWidget(row, 1)) {
        const auto id = applications_->item(row, 0)->text().trimmed();
        // Qt exposes the current combo selection as its accessible name.
        picker->setAccessibleDescription(id.isEmpty() ? tr("Application typing mode")
                                                      : tr("Typing mode for %1").arg(id));
    }
}

void SettingsWindow::addApplication(const QString& program, const QString& mode)
{
    if (applications_->rowCount() >= 128)
        return;
    const auto row = applications_->rowCount();
    applications_->insertRow(row);
    applications_->setItem(row, 0, new QTableWidgetItem(program));
    auto* modes = new QComboBox;
    populateModes(*modes, true);
    if (modes->findData(mode) < 0)
        modes->addItem(fromView(Multilingual.label), mode);
    modes->setCurrentIndex(modes->findData(mode));
    applications_->setCellWidget(row, 1, modes);
    labelApplicationMode(row);
    connect(modes, &QComboBox::currentIndexChanged, this, [this] {
        if (!loading_) {
            applicationsDirty_ = true;
            updateDraftActions();
        }
    });
    if (!loading_) {
        applications_->selectRow(row);
        if (program.isEmpty())
            applications_->editItem(applications_->item(row, 0));
        updateDraftActions();
    }
}

bool SettingsWindow::hasApplicationDraft() const
{
    // The table model only receives inline edits when the delegate commits.
    const auto index = applications_->currentIndex();
    if (index.isValid() && index.column() == 0) {
        if (const auto* editor = qobject_cast<QLineEdit*>(applications_->indexWidget(index)))
            return applicationsDirty_ || editor->text() != index.data().toString();
    }
    return applicationsDirty_;
}

void SettingsWindow::loadApplications()
{
    loading_ = true;
    applications_->setRowCount(0);
    applicationBase_ = settings_.values.value(rulesKey);
    const auto rules = parseApplicationModes(applicationBase_.toString().toStdString());
    // A constrained Fcitx option can look empty when the saved map is invalid.
    // Only the controller supplies the rows. Never replace a hidden map.
    rulesReadable_ = applicationBase_.isValid() && rules.has_value()
        && Settings::serializeApplicationModes(Settings{}.applicationModes()).has_value();
    if (rulesReadable_) {
        applicationHelp_->setText(tr("Choose a mode for an exact Fcitx application ID. Other apps use your default typing mode."));
        for (const auto& [program, mode] : *rules)
            addApplication(fromView(program), fromView(mode));
    } else {
        applicationHelp_->setText(tr("Cannot display the saved rules safely. Back up the settings, check the application IDs and modes, then reload."));
    }
    applicationsDirty_ = false;
    loading_ = false;
    updateDraftActions();
}

void SettingsWindow::saveApplications()
{
    EngineOptions rules;
    for (int row = 0; row < applications_->rowCount(); ++row) {
        const auto program = applications_->item(row, 0)->text().trimmed().toStdString();
        const auto selected = qobject_cast<QComboBox*>(applications_->cellWidget(row, 1))->currentData().toString();
        if (!rules.emplace(program, selected.toStdString()).second) {
            setMessage(tr("Each application ID can appear only once."));
            return;
        }
    }
    const auto serialized = Settings::serializeApplicationModes(rules);
    if (!serialized) {
        setMessage(tr("Use IDs of 1–256 characters without spaces, controls, = or ;. Keep the rule list within 64 KiB."));
        return;
    }
    const auto latest = readTypingSettings();
    if (!latest.error.isEmpty()) {
        setMessage(latest.error);
        return;
    }
    if (latest.values.value(rulesKey) != applicationBase_) {
        setMessage(tr("Application rules changed elsewhere. Reset the draft to load the latest rules."));
        return;
    }
    if (apply({{rulesKey, fromView(*serialized)}}))
        loadApplications();
}

void SettingsWindow::updateDraftActions()
{
    if (loading_)
        return;
    const bool available = !settings_.values.isEmpty();
    const bool dirty = !preferencePatch().isEmpty();
    for (auto* field : preferences_)
        field->setEnabled(available);
    savePreferences_->setEnabled(available && dirty);
    reloadPreferences_->setEnabled(available && dirty);
    const bool editable = available && rulesReadable_;
    applications_->setEnabled(editable);
    addApp_->setEnabled(editable && applications_->rowCount() < 128);
    previousAppButton_->setEnabled(addApp_->isEnabled() && !previousApp_.isEmpty());
    removeApp_->setEnabled(editable && applications_->currentRow() >= 0);
    saveApps_->setEnabled(editable && applicationsDirty_);
    reloadApps_->setText(rulesReadable_ ? tr("Reset draft") : tr("Reload rules"));
    reloadApps_->setEnabled(available && (applicationsDirty_ || !rulesReadable_));
}

void SettingsWindow::renderSetup()
{
    setupReport_ = collectSetupReport();
    setupStatus_->setText(setupReport_.status);
    checks_->clear();
    for (const auto& check : setupReport_.checks) {
        auto* item = new QTreeWidgetItem(checks_, {check.title, check.state});
        item->setData(0, Qt::UserRole, check.detail);
    }
    checks_->setCurrentItem(checks_->topLevelItem(0));
}

void SettingsWindow::setMessage(const QString& text)
{
    message_->setText(text);
}

void SettingsWindow::closeEvent(QCloseEvent* event)
{
#ifndef QT_NO_SESSIONMANAGER
    if (qApp->isSavingSession()) {
        QWidget::closeEvent(event);
        return;
    }
#endif
    if ((hasApplicationDraft() || !preferencePatch().isEmpty())
        && QMessageBox::question(this, tr("Discard unsaved changes"),
            tr("Close this window and discard your unsaved preferences or application rules?"),
            QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Discard) {
        event->ignore();
        return;
    }
    QWidget::closeEvent(event);
}

} // namespace

std::unique_ptr<QWidget> makeSettingsWindow()
{
    return std::make_unique<SettingsWindow>();
}

} // namespace st::fcitx5
