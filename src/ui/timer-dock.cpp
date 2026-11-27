// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/timer-dock.hpp"
#include "controller/timer-controller.hpp"
#include "ui/look.hpp"
#include "ui/style-editor.hpp"
#include "ui/timer-dialog.hpp"

#include <obs-module.h>

#include <QApplication>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QShortcut>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QVBoxLayout>

namespace timemanager {

namespace {
QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

QColor phaseColor(Phase phase)
{
	switch (phase) {
	case Phase::Warning:
		return look::warning;
	case Phase::Danger:
	case Phase::Overtime:
		return look::onAir;
	case Phase::Normal:
		break;
	}
	return look::text;
}

const char *phaseName(Phase phase)
{
	switch (phase) {
	case Phase::Warning:
		return "warning";
	case Phase::Danger:
		return "danger";
	case Phase::Overtime:
		return "overtime";
	case Phase::Normal:
		break;
	}
	return "normal";
}

// TAKE from the keyboard, as in EasyMatrix and QuickOverlay: Ctrl+Return (⌘ on the Mac).
QKeySequence takeKeys()
{
	return QKeySequence(Qt::CTRL | Qt::Key_Return);
}

// One row per timer: a dot (red on air, orange ready), the name, a play or pause mark once it has
// run, and on the right the time in its colour. Painted from the controller at every refresh, so
// the list never holds old times.
class TimerRowDelegate : public QStyledItemDelegate {
public:
	explicit TimerRowDelegate(TimerController *controller, QObject *parent)
		: QStyledItemDelegate(parent), controller_(controller)
	{
	}

	void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
	{
		// The row's background and selection only: the base delegate would draw the name too, so the
		// text is cleared after the option is filled from the model.
		QStyleOptionViewItem base = option;
		initStyleOption(&base, index);
		base.text.clear();
		const QWidget *view = option.widget;
		(view ? view->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &base, p, view);
		const Timer *t = controller_ ? controller_->project().find(index.data(Qt::UserRole).toString()) : nullptr;
		if (!t)
			return;
		const Now now = controller_->now();
		const QRect area = option.rect.adjusted(8, 0, -8, 0);
		p->save();
		p->setRenderHint(QPainter::Antialiasing);
		const auto &project = controller_->project();
		const bool onAir = t->id == project.onAirId;
		const bool ready = !onAir && t->id == project.selectedId;
		if (onAir || ready) {
			p->setPen(Qt::NoPen);
			p->setBrush(onAir ? look::onAir : look::pending);
			p->drawEllipse(QRectF(area.left(), area.center().y() - 3, 6, 6));
		}
		QFont timeFont = option.font;
		timeFont.setBold(true);
		timeFont.setPointSizeF(option.font.pointSizeF() * 1.25);
		const QString time = t->display(now);
		const int timeWidth = QFontMetrics(timeFont).horizontalAdvance(time);
		// Running: a green play mark; paused: two orange bars.
		const int markWidth = t->controllable() && t->started() ? 14 : 0;
		if (markWidth) {
			const double cy = area.center().y(), x = area.right() - timeWidth - 12;
			p->setPen(Qt::NoPen);
			if (t->running) {
				p->setBrush(look::live);
				const QPointF tri[3] = {{x, cy - 4}, {x, cy + 4}, {x + 7, cy}};
				p->drawPolygon(tri, 3);
			} else {
				p->setBrush(look::pending);
				p->drawRect(QRectF(x, cy - 4, 2.5, 8));
				p->drawRect(QRectF(x + 4.5, cy - 4, 2.5, 8));
			}
		}
		p->setPen(look::text);
		p->setFont(option.font);
		const QRect nameRect = area.adjusted(14, 0, -timeWidth - 12 - markWidth, 0);
		p->drawText(nameRect, Qt::AlignVCenter | Qt::AlignLeft,
			    QFontMetrics(option.font).elidedText(t->name, Qt::ElideRight, nameRect.width()));
		p->setFont(timeFont);
		p->setPen(phaseColor(t->phase(now)));
		p->drawText(area, Qt::AlignVCenter | Qt::AlignRight, time);
		p->restore();
	}

	QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
	{
		QSize size = QStyledItemDelegate::sizeHint(option, index);
		size.setHeight(qMax(size.height(), 28));
		return size;
	}

private:
	QPointer<TimerController> controller_;
};
} // namespace

TimerDock::TimerDock(TimerController *controller, QWidget *parent) : QWidget(parent), controller_(controller)
{
	setObjectName("timeManager");
	setAttribute(Qt::WA_StyledBackground);
	setStyleSheet(look::styleSheet());

	auto *column = new QVBoxLayout(this);
	column->setContentsMargins(8, 6, 8, 8);
	column->setSpacing(6);

	// The panel's own commands, on the right as in QuickOverlay: information, new, edit, remove.
	auto *header = new QHBoxLayout;
	header->setSpacing(6);
	auto *title = new QLabel(text("Dock.Timers"), this);
	title->setObjectName("sectionTitle");
	auto *about = look::iconButton(look::icon::info, text("Dock.About.Tip"), QStringLiteral("i"));
	auto *add = look::iconButton(look::icon::plus, text("Dock.Add.Tip"), QStringLiteral("+"));
	edit_ = look::iconButton(look::icon::edit, text("Dock.Edit.Tip"), QStringLiteral("E"));
	remove_ = look::iconButton(look::icon::trash, text("Dock.Remove.Tip"), QStringLiteral("X"));
	auto *styles = look::iconButton(look::icon::editor, text("Dock.Editor.Tip"), QStringLiteral("S"));
	header->addWidget(title);
	header->addStretch(1);
	header->addWidget(about);
	header->addWidget(styles);
	header->addWidget(add);
	header->addWidget(edit_);
	header->addWidget(remove_);
	column->addLayout(header);

	list_ = new QListWidget(this);
	list_->setItemDelegate(new TimerRowDelegate(controller, list_));
	list_->setUniformItemSizes(true);
	list_->setDragDropMode(QAbstractItemView::InternalMove);
	list_->setDefaultDropAction(Qt::MoveAction);
	list_->setContextMenuPolicy(Qt::CustomContextMenu);
	list_->setToolTip(text("Dock.List.Tip"));
	column->addWidget(list_, 1);

	// The selected timer, large: what the operator watches.
	name_ = new QLabel(this);
	name_->setObjectName("timerName");
	name_->setAlignment(Qt::AlignCenter);
	time_ = new QLabel(this);
	time_->setObjectName("bigTime");
	time_->setAlignment(Qt::AlignCenter);
	column->addWidget(name_);
	column->addWidget(time_);

	auto *commands = new QHBoxLayout;
	commands->setSpacing(6);
	reset_ = look::iconButton(look::icon::reset, text("Dock.Reset.Tip"), QStringLiteral("R"));
	minus_ = look::iconButton(look::icon::minus, text("Dock.Minus.Tip"), QStringLiteral("-"));
	plus_ = look::iconButton(look::icon::plus, text("Dock.Plus.Tip"), QStringLiteral("+"));
	start_ = new QPushButton(text("Dock.Start"), this);
	start_->setObjectName("start");
	start_->setToolTip(text("Dock.Start.Tip"));
	commands->addWidget(reset_);
	commands->addWidget(minus_);
	commands->addWidget(plus_);
	commands->addWidget(start_, 1);
	column->addLayout(commands);

	// On air: TAKE, and Clear at the edge, away from it, as in QuickOverlay.
	auto *air = new QHBoxLayout;
	air->setSpacing(6);
	take_ = new QPushButton(text("Dock.Take"), this);
	take_->setObjectName("take");
	take_->setToolTip(text("Dock.Take.Tip").arg(takeKeys().toString(QKeySequence::NativeText)));
	clear_ = look::iconButton(look::icon::clear, text("Dock.Clear.Tip"), QStringLiteral("X"));
	air->addWidget(take_, 1);
	air->addWidget(clear_);
	column->addLayout(air);

	// The message to the speaker: written here, on screen only after Show (or Return).
	auto *messageTitle = new QLabel(text("Dock.Message"), this);
	messageTitle->setObjectName("sectionTitle");
	column->addSpacing(4);
	column->addWidget(messageTitle);
	auto *messageRow = new QHBoxLayout;
	messageRow->setSpacing(6);
	message_ = new QLineEdit(this);
	message_->setPlaceholderText(text("Dock.Message.Placeholder"));
	message_->setClearButtonEnabled(true);
	showMessage_ = new QPushButton(text("Dock.Message.Show"), this);
	showMessage_->setObjectName("showMessage");
	showMessage_->setCheckable(true);
	showMessage_->setToolTip(text("Dock.Message.Show.Tip"));
	messageRow->addWidget(message_, 1);
	messageRow->addWidget(showMessage_);
	column->addLayout(messageRow);

	auto *shortcut = new QShortcut(takeKeys(), this);
	shortcut->setContext(Qt::WidgetWithChildrenShortcut);

	connect(add, &QPushButton::clicked, this, &TimerDock::addTimer);
	connect(styles, &QPushButton::clicked, this, &TimerDock::showEditor);
	connect(about, &QPushButton::clicked, this, &TimerDock::showAbout);
	connect(edit_, &QPushButton::clicked, this, [this] {
		if (controller_)
			editTimer(controller_->project().selectedId);
	});
	connect(remove_, &QPushButton::clicked, this, [this] {
		if (controller_)
			removeTimer(controller_->project().selectedId);
	});
	connect(reset_, &QPushButton::clicked, controller, &TimerController::resetSelected);
	connect(minus_, &QPushButton::clicked, controller, &TimerController::removeMinuteSelected);
	connect(plus_, &QPushButton::clicked, controller, &TimerController::addMinuteSelected);
	connect(start_, &QPushButton::clicked, controller, &TimerController::toggleSelected);
	connect(take_, &QPushButton::clicked, controller, &TimerController::take);
	connect(clear_, &QPushButton::clicked, controller, &TimerController::clear);
	connect(shortcut, &QShortcut::activated, controller, &TimerController::take);
	connect(list_, &QListWidget::currentRowChanged, this, [this](int row) {
		if (controller_ && row >= 0 && row < controller_->project().timers.size())
			controller_->select(controller_->project().timers[row].id);
	});
	connect(list_, &QListWidget::itemDoubleClicked, this,
		[this](QListWidgetItem *row) { editTimer(row->data(Qt::UserRole).toString()); });
	connect(list_, &QWidget::customContextMenuRequested, this, &TimerDock::showMenu);
	// A drop moves the row in the list; the controller moves the timer, and the list follows it.
	connect(list_->model(), &QAbstractItemModel::rowsMoved, this,
		[this](const QModelIndex &, int start, int, const QModelIndex &, int row) {
			if (!controller_)
				return;
			const int to = row > start ? row - 1 : row;
			QTimer::singleShot(0, controller_, [c = controller_, start, to] {
				if (c)
					c->moveTimer(start, to);
			});
		});
	auto showTyped = [this] {
		if (!controller_)
			return;
		controller_->setMessageText(message_->text());
		controller_->setMessageVisible(!message_->text().trimmed().isEmpty());
	};
	connect(message_, &QLineEdit::returnPressed, this, showTyped);
	connect(showMessage_, &QPushButton::clicked, this, [this, showTyped](bool checked) {
		if (!controller_)
			return;
		if (checked)
			showTyped();
		else
			controller_->setMessageVisible(false);
		refresh();
	});
	connect(controller, &TimerController::stateChanged, this, &TimerDock::refresh);

	// The times move on their own: repainted ten times a second, so a second never shows late.
	auto *clock = new QTimer(this);
	clock->setInterval(100);
	connect(clock, &QTimer::timeout, this, &TimerDock::tick);
	clock->start();
	refresh();
}

void TimerDock::rebuildList()
{
	const auto &project = controller_->project();
	QByteArray signature;
	for (const auto &t : project.timers)
		signature += t.id.toUtf8() + '\x1f' + t.name.toUtf8() + '\x1e';
	if (signature == shownList_ && list_->count() == project.timers.size())
		return;
	shownList_ = signature;
	const QSignalBlocker block(list_);
	list_->clear();
	for (const auto &t : project.timers) {
		auto *row = new QListWidgetItem(t.name, list_);
		row->setData(Qt::UserRole, t.id);
	}
}

void TimerDock::refresh()
{
	if (!controller_)
		return;
	rebuildList();
	const auto &project = controller_->project();
	{
		const QSignalBlocker block(list_);
		list_->setCurrentRow(project.indexOf(project.selectedId));
	}
	remove_->setEnabled(project.timers.size() > 1);
	const Timer *t = controller_->selected();
	edit_->setEnabled(t);
	const bool controllable = t && t->controllable();
	reset_->setEnabled(controllable && t->started());
	minus_->setEnabled(controllable);
	plus_->setEnabled(controllable);
	start_->setEnabled(controllable);
	start_->setText(text(controllable && t->running ? "Dock.Pause" : "Dock.Start"));
	look::setStyleProperty(start_, "running", controllable && t->running ? "true" : "false");
	take_->setEnabled(controller_->canTake());
	clear_->setEnabled(!project.onAirId.isEmpty());

	const auto &message = project.message;
	showMessage_->setChecked(message.visible);
	showMessage_->setText(text(message.visible ? "Dock.Message.Hide" : "Dock.Message.Show"));
	if (!message_->hasFocus() && message_->text() != message.text)
		message_->setText(message.text);
	tick();
}

void TimerDock::tick()
{
	if (!controller_)
		return;
	list_->viewport()->update();
	const Timer *t = controller_->selected();
	if (!t) {
		name_->clear();
		time_->clear();
		return;
	}
	const Now now = controller_->now();
	name_->setText(t->name);
	time_->setText(t->display(now));
	look::setStyleProperty(time_, "phase", QString::fromLatin1(phaseName(t->phase(now))));
	// Reset becomes available as soon as a timer has run, even without a click.
	reset_->setEnabled(t->controllable() && t->started());
}

void TimerDock::showMenu(const QPoint &at)
{
	if (!controller_)
		return;
	auto *row = list_->itemAt(at);
	const QString id = row ? row->data(Qt::UserRole).toString() : QString();
	QMenu menu(this);
	menu.setStyleSheet(look::styleSheet());
	if (!id.isEmpty()) {
		connect(menu.addAction(text("Menu.Edit")), &QAction::triggered, this, [this, id] { editTimer(id); });
		connect(menu.addAction(text("Menu.Duplicate")), &QAction::triggered, controller_,
			[c = controller_, id] { c->duplicateTimer(id); });
		const int index = list_->row(row);
		auto *up = menu.addAction(text("Menu.MoveUp"));
		up->setEnabled(index > 0);
		connect(up, &QAction::triggered, controller_, [c = controller_, index] { c->moveTimer(index, index - 1); });
		auto *down = menu.addAction(text("Menu.MoveDown"));
		down->setEnabled(index + 1 < list_->count());
		connect(down, &QAction::triggered, controller_,
			[c = controller_, index] { c->moveTimer(index, index + 1); });
	}
	connect(menu.addAction(text("Menu.New")), &QAction::triggered, this, &TimerDock::addTimer);
	if (!id.isEmpty()) {
		menu.addSeparator();
		auto *remove = menu.addAction(text("Menu.Remove"));
		remove->setEnabled(list_->count() > 1);
		connect(remove, &QAction::triggered, this, [this, id] { removeTimer(id); });
	}
	menu.exec(list_->viewport()->mapToGlobal(at));
}

void TimerDock::addTimer()
{
	if (!controller_)
		return;
	Timer fresh;
	fresh.name = text("Timer.NewName").arg(controller_->project().timers.size() + 1);
	fresh.styleId = controller_->selected() ? controller_->selected()->styleId : QString();
	TimerDialog dialog(fresh, controller_->project().styles, text("Timer.New.Title"), this);
	if (dialog.exec() == QDialog::Accepted && controller_)
		controller_->addTimer(dialog.timer());
}

void TimerDock::editTimer(const QString &id)
{
	if (!controller_)
		return;
	const Timer *t = controller_->project().find(id);
	if (!t)
		return;
	TimerDialog dialog(*t, controller_->project().styles, text("Timer.Edit.Title"), this);
	if (dialog.exec() == QDialog::Accepted && controller_)
		controller_->updateTimer(dialog.timer());
}

void TimerDock::removeTimer(const QString &id)
{
	if (!controller_)
		return;
	const Timer *t = controller_->project().find(id);
	if (!t || controller_->project().timers.size() <= 1)
		return;
	QMessageBox box(QMessageBox::Question, text("Remove.Title"), text("Remove.Text").arg(t->name),
			QMessageBox::Yes | QMessageBox::Cancel, this);
	box.setStyleSheet(look::styleSheet());
	box.setDefaultButton(QMessageBox::Cancel);
	if (box.exec() == QMessageBox::Yes && controller_)
		controller_->removeTimer(id);
}

void TimerDock::showEditor()
{
	if (!controller_)
		return;
	const Timer *t = controller_->selected();
	const QString styleId = t ? controller_->project().styleOf(*t)->id : controller_->project().styles.first().id;
	if (editor_) {
		editor_->showStyle(styleId);
		editor_->show();
		editor_->raise();
		editor_->activateWindow();
		return;
	}
	// Not modal and not a child window of the panel: it stays open beside OBS during the show, as
	// a utility window above OBS's.
	editor_ = new StyleEditor(controller_, styleId, window());
	editor_->setWindowFlags(Qt::Tool | Qt::WindowTitleHint | Qt::WindowSystemMenuHint |
				Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
	connect(editor_, &QDialog::finished, this, [this] {
		StyleEditor *closing = editor_;
		editor_ = nullptr;
		if (!closing)
			return;
		// The preview stops drawing now; the window goes once libobs-opengl has nothing queued for it.
		closing->retirePreview();
		QTimer::singleShot(150, closing, &QObject::deleteLater);
	});
	editor_->show();
}

void TimerDock::shutdown()
{
	delete editor_.data();
}

void TimerDock::showAbout()
{
	QMessageBox box(this);
	box.setStyleSheet(look::styleSheet());
	box.setWindowTitle(text("About.Title"));
	box.setTextFormat(Qt::RichText);
	box.setText(text("About.Text").arg(QStringLiteral(TIMEMANAGER_VERSION), QStringLiteral(TIMEMANAGER_TESTED_OBS)));
	box.exec();
}

} // namespace timemanager
