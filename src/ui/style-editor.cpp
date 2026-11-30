// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/style-editor.hpp"
#include "controller/timer-controller.hpp"
#include "ui/look.hpp"
#include "ui/style-preview.hpp"

#include <obs-module.h>

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QFontComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace timemanager {

namespace {
QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

const char *elementKeys[elementKinds] = {"Element.Time", "Element.Name", "Element.Message", "Element.Clock"};

QSpinBox *number(int min, int max, const QString &prefix)
{
	auto *s = new QSpinBox;
	s->setRange(min, max);
	s->setButtonSymbols(QAbstractSpinBox::NoButtons);
	s->setPrefix(prefix);
	s->setKeyboardTracking(false);
	s->setMinimumWidth(56);
	return s;
}

// A colour button shows its colour as a swatch.
void showColor(QPushButton *button, const QString &color)
{
	QPixmap swatch(28, 14);
	swatch.fill(Qt::transparent);
	QPainter p(&swatch);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QColor(0x3f, 0x42, 0x4e));
	p.setBrush(QColor(color));
	p.drawRoundedRect(QRectF(0.5, 0.5, 27, 13), 3, 3);
	p.end();
	button->setIcon(QIcon(swatch));
	button->setIconSize(swatch.size());
	button->setText(QColor(color).name(QColor::HexRgb));
}
} // namespace

StyleEditor::StyleEditor(TimerController *controller, const QString &styleId, QWidget *parent)
	: QDialog(parent), controller_(controller), styleId_(styleId)
{
	setWindowTitle(text("Editor.Title"));
	setStyleSheet(look::styleSheet() + QStringLiteral(R"(
QLineEdit, QSpinBox, QComboBox, QFontComboBox { padding: 1px 5px; min-height: 18px; }
QPushButton { padding: 2px 8px; }
#formLabel { color: #a0a3b4; }
QListWidget::item { padding: 2px 4px; }
)"));
	setModal(false);
	resize(980, 560);

	auto label = [](const QString &t) {
		auto *l = new QLabel(t);
		l->setObjectName("formLabel");
		return l;
	};

	// Left: the style and its elements; right: the preview.
	auto *columns = new QHBoxLayout(this);
	columns->setContentsMargins(10, 10, 10, 10); // The suite's dialog: 10 px margins, 8 between blocks.
	columns->setSpacing(8);
	auto *left = new QVBoxLayout;
	left->setSpacing(6);
	columns->addLayout(left, 0);

	auto *styleRow = new QHBoxLayout;
	styleRow->setSpacing(6);
	styles_ = new QComboBox;
	auto *add = look::iconButton(look::icon::plus, text("Editor.Style.New.Tip"), QStringLiteral("+"));
	remove_ = look::iconButton(look::icon::trash, text("Editor.Style.Remove.Tip"), QStringLiteral("-"));
	styleRow->addWidget(styles_, 1);
	styleRow->addWidget(add);
	styleRow->addWidget(remove_);
	left->addLayout(styleRow);

	auto *top = new QFormLayout;
	name_ = new QLineEdit;
	top->addRow(label(text("Editor.Name")), name_);
	left->addLayout(top);

	auto *elementsTitle = new QLabel(text("Editor.Elements"));
	elementsTitle->setObjectName("sectionTitle");
	left->addWidget(elementsTitle);
	elements_ = new QListWidget;
	elements_->setToolTip(text("Editor.Elements.Tip"));
	for (const char *key : elementKeys) {
		auto *item = new QListWidgetItem(text(key), elements_);
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(Qt::Checked);
	}
	elements_->setFixedHeight(4 * 26 + 6);
	left->addWidget(elements_);

	form_ = new QFormLayout;
	form_->setHorizontalSpacing(8);
	form_->setVerticalSpacing(4);
	form_->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	x_ = number(-8000, 16000, QStringLiteral("X "));
	y_ = number(-8000, 16000, QStringLiteral("Y "));
	w_ = number(4, 16000, QStringLiteral("↔ "));
	h_ = number(4, 16000, QStringLiteral("↕ "));
	auto *position = new QHBoxLayout;
	position->addWidget(x_);
	position->addWidget(y_);
	auto *size = new QHBoxLayout;
	size->addWidget(w_);
	size->addWidget(h_);
	font_ = new QFontComboBox;
	size_ = number(1, 2000, QString());
	size_->setSuffix(QStringLiteral(" pt"));
	bold_ = new QCheckBox(text("Editor.Bold"));
	auto *fontSize = new QHBoxLayout;
	fontSize->addWidget(size_);
	fontSize->addWidget(bold_);
	fontSize->addStretch(1);
	align_ = new QComboBox;
	align_->addItem(text("Editor.Align.Left"), int(Align::Left));
	align_->addItem(text("Editor.Align.Center"), int(Align::Center));
	align_->addItem(text("Editor.Align.Right"), int(Align::Right));
	color_ = new QPushButton;
	warning_ = new QPushButton;
	danger_ = new QPushButton;
	overtime_ = new QPushButton;
	seconds_ = new QCheckBox(text("Timer.Seconds.Check"));
	form_->addRow(label(text("Editor.Position")), position);
	form_->addRow(label(text("Editor.Size")), size);
	form_->addRow(label(text("Editor.Font")), font_);
	form_->addRow(label(text("Editor.FontSize")), fontSize);
	form_->addRow(label(text("Editor.Align")), align_);
	form_->addRow(label(text("Editor.Color")), color_);
	form_->addRow(label(text("Editor.Color.Warning")), warning_);
	form_->addRow(label(text("Editor.Color.Danger")), danger_);
	form_->addRow(label(text("Editor.Color.Overtime")), overtime_);
	form_->addRow(label(text("Editor.Clock")), seconds_);
	left->addLayout(form_);
	left->addStretch(1);
	auto *note = new QLabel(text("Editor.Note"));
	note->setObjectName("muted");
	note->setWordWrap(true);
	left->addWidget(note);

	preview_ = new StylePreview;
	columns->addWidget(preview_, 1);

	// Shown while the editor is open, so its sources draw as on air.
	previewScene_ = obs_scene_create_private("TimeManager preview");
	obs_source_inc_showing(obs_scene_get_source(previewScene_));

	connect(styles_, &QComboBox::currentIndexChanged, this, [this](int i) {
		if (!loading_ && i >= 0)
			showStyle(styles_->itemData(i).toString());
	});
	connect(add, &QPushButton::clicked, this, &StyleEditor::newStyle);
	connect(remove_, &QPushButton::clicked, this, &StyleEditor::removeStyle);
	connect(name_, &QLineEdit::editingFinished, this, [this] {
		const QString name = name_->text().trimmed();
		if (!name.isEmpty())
			edit([name](Style &s) { s.name = name; });
	});
	connect(elements_, &QListWidget::currentRowChanged, this, [this](int row) {
		if (loading_ || row < 0)
			return;
		element_ = row;
		preview_->setSelected(row);
		loadElement();
	});
	connect(elements_, &QListWidget::itemChanged, this, [this](QListWidgetItem *item) {
		if (loading_)
			return;
		const bool on = item->checkState() == Qt::Checked;
		const int row = elements_->row(item);
		edit([row, on](Style &s) { s.elements[row].visible = on; });
	});
	auto onNumber = [this](QSpinBox *box, const std::function<void(Element &, int)> &apply) {
		connect(box, &QSpinBox::valueChanged, this, [this, apply](int v) {
			if (!loading_)
				editElement([&](Element &e) { apply(e, v); });
		});
	};
	onNumber(x_, [](Element &e, int v) { e.rect.moveLeft(v); });
	onNumber(y_, [](Element &e, int v) { e.rect.moveTop(v); });
	onNumber(w_, [](Element &e, int v) { e.rect.setWidth(v); });
	onNumber(h_, [](Element &e, int v) { e.rect.setHeight(v); });
	onNumber(size_, [](Element &e, int v) { e.size = v; });
	connect(font_, &QFontComboBox::currentFontChanged, this, [this](const QFont &f) {
		if (!loading_)
			editElement([&](Element &e) { e.font = f.family(); });
	});
	connect(bold_, &QCheckBox::toggled, this, [this](bool on) {
		if (!loading_)
			editElement([on](Element &e) { e.bold = on; });
	});
	connect(seconds_, &QCheckBox::toggled, this, [this](bool on) {
		if (!loading_)
			editElement([on](Element &e) { e.seconds = on; });
	});
	connect(align_, &QComboBox::currentIndexChanged, this, [this](int i) {
		if (!loading_ && i >= 0)
			editElement([this, i](Element &e) { e.align = Align(align_->itemData(i).toInt()); });
	});
	connect(color_, &QPushButton::clicked, this, [this] { chooseColor(&Element::color); });
	connect(warning_, &QPushButton::clicked, this, [this] { chooseColor(&Element::warningColor); });
	connect(danger_, &QPushButton::clicked, this, [this] { chooseColor(&Element::dangerColor); });
	connect(overtime_, &QPushButton::clicked, this, [this] { chooseColor(&Element::overtimeColor); });
	connect(preview_, &StylePreview::elementSelected, this, [this](int kind) {
		if (kind < 0)
			return;
		element_ = kind;
		const QSignalBlocker block(elements_);
		elements_->setCurrentRow(kind);
		loadElement();
	});
	connect(preview_, &StylePreview::elementMoved, this,
		[this](int kind, const QRectF &rect) { edit([kind, rect](Style &s) { s.elements[kind].rect = rect; }); });
	connect(controller, &TimerController::stateChanged, this, &StyleEditor::refresh);
	// Return confirms a number, not a button: no button of the editor is the dialog's default.
	for (auto *button : findChildren<QPushButton *>()) {
		button->setAutoDefault(false);
		button->setDefault(false);
	}

	refresh();
	elements_->setCurrentRow(element_);
	preview_->setSelected(element_);
}

StyleEditor::~StyleEditor()
{
	preview_->shutdownDisplay();
	obs_source_dec_showing(obs_scene_get_source(previewScene_));
	scenes::clear(previewScene_);
	obs_scene_release(previewScene_);
	scenes::releaseAll(previewCache_);
}

void StyleEditor::retirePreview()
{
	preview_->suspendDisplay();
}

const Style *StyleEditor::currentStyle() const
{
	return controller_ ? controller_->project().findStyle(styleId_) : nullptr;
}

void StyleEditor::showStyle(const QString &styleId)
{
	if (!controller_ || !controller_->project().findStyle(styleId))
		return;
	styleId_ = styleId;
	refresh();
}

void StyleEditor::refresh()
{
	if (!controller_)
		return;
	const auto &project = controller_->project();
	if (!project.findStyle(styleId_) && !project.styles.isEmpty()) {
		showStyle(project.styles.first().id);
		return;
	}
	const Style *style = currentStyle();
	if (!style)
		return;
	loading_ = true;
	styles_->clear();
	for (const auto &s : project.styles)
		styles_->addItem(s.name, s.id);
	styles_->setCurrentIndex(styles_->findData(styleId_));
	remove_->setEnabled(project.styles.size() > 1);
	if (!name_->hasFocus())
		name_->setText(style->name);
	for (int k = 0; k < elementKinds && k < style->elements.size(); ++k)
		elements_->item(k)->setCheckState(style->elements[k].visible ? Qt::Checked : Qt::Unchecked);
	loading_ = false;
	rebuildPreview();
	preview_->setContent(obs_scene_get_source(previewScene_), *style);
	loadElement();
}

void StyleEditor::rebuildPreview()
{
	const auto &project = controller_->project();
	const QString timerId = project.selectedId;
	if (previewBuilt_.styleId != styleId_ || previewBuilt_.timerId != timerId) {
		previewBuilt_ = scenes::build(previewScene_, previewCache_, project, timerId, styleId_, true);
		scenes::releaseUnused(previewCache_, previewBuilt_.keys);
	} else {
		scenes::place(previewBuilt_, project, true);
	}
}

void StyleEditor::loadElement()
{
	const Style *style = currentStyle();
	if (!style || element_ < 0 || element_ >= style->elements.size())
		return;
	const Element &e = style->elements[element_];
	loading_ = true;
	x_->setValue(qRound(e.rect.x()));
	y_->setValue(qRound(e.rect.y()));
	w_->setValue(qRound(e.rect.width()));
	h_->setValue(qRound(e.rect.height()));
	font_->setCurrentFont(QFont(e.font));
	size_->setValue(e.size);
	bold_->setChecked(e.bold);
	align_->setCurrentIndex(align_->findData(int(e.align)));
	showColor(color_, e.color);
	showColor(warning_, e.warningColor);
	showColor(danger_, e.dangerColor);
	showColor(overtime_, e.overtimeColor);
	seconds_->setChecked(e.seconds);
	const bool time = e.kind == ElementKind::Time;
	form_->setRowVisible(warning_, time);
	form_->setRowVisible(danger_, time);
	form_->setRowVisible(overtime_, time);
	form_->setRowVisible(seconds_, e.kind == ElementKind::Clock);
	loading_ = false;
}

void StyleEditor::edit(const std::function<void(Style &)> &change)
{
	const Style *current = currentStyle();
	if (!current || !controller_)
		return;
	Style style = *current;
	change(style);
	controller_->updateStyle(style);
}

void StyleEditor::editElement(const std::function<void(Element &)> &change)
{
	const int k = element_;
	edit([&](Style &s) {
		if (k >= 0 && k < s.elements.size())
			change(s.elements[k]);
	});
}

void StyleEditor::chooseColor(QString Element::*field)
{
	const Style *style = currentStyle();
	if (!style || element_ < 0 || element_ >= style->elements.size())
		return;
	const QColor chosen = QColorDialog::getColor(QColor(style->elements[element_].*field), this, text("Editor.Color"),
						     QColorDialog::ShowAlphaChannel);
	if (!chosen.isValid())
		return;
	const QString value = chosen.name(chosen.alpha() < 255 ? QColor::HexArgb : QColor::HexRgb);
	editElement([&](Element &e) { e.*field = value; });
}

void StyleEditor::newStyle()
{
	const Style *style = currentStyle();
	if (!style || !controller_)
		return;
	bool ok = false;
	const QString name = QInputDialog::getText(this, text("Editor.Style.New.Title"), text("Editor.Name"),
						   QLineEdit::Normal, text("Editor.Style.CopyName").arg(style->name), &ok)
				     .trimmed();
	if (!ok || name.isEmpty() || !controller_)
		return;
	const QString id = controller_->duplicateStyle(styleId_, name);
	if (!id.isEmpty())
		showStyle(id);
}

void StyleEditor::removeStyle()
{
	const Style *style = currentStyle();
	if (!style || !controller_ || controller_->project().styles.size() <= 1)
		return;
	if (look::confirm(this, text("Editor.Style.Remove.Title"), text("Editor.Style.Remove.Text").arg(style->name),
			  text("Common.Delete")) &&
	    controller_)
		controller_->removeStyle(styleId_);
}

} // namespace timemanager
