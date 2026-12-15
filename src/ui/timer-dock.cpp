// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/timer-dock.hpp"
#include "controller/timer-controller.hpp"
#include "obs/channel-hub.hpp"
#include "ui/about.hpp"
#include "ui/look.hpp"
#include "ui/style-editor.hpp"
#include "ui/timer-dialog.hpp"
#include "ui/timer-table.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <cstdlib>
#include <memory>

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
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

// TAKE from the keyboard, as in EasyMatrix and QuickOverlay: Ctrl+Return (⌘ on the Mac).
QKeySequence takeKeys()
{
	return QKeySequence(Qt::CTRL | Qt::Key_Return);
}

// OBS's transitions by name, in OBS's order.
QStringList obsTransitions()
{
	QStringList names;
	obs_frontend_source_list list = {};
	obs_frontend_get_transitions(&list);
	for (size_t i = 0; i < list.sources.num; ++i)
		names.append(QString::fromUtf8(obs_source_get_name(list.sources.array[i])));
	obs_frontend_source_list_free(&list);
	return names;
}

QString obsCurrentTransition()
{
	QString name;
	if (obs_source_t *t = obs_frontend_get_current_transition()) {
		name = QString::fromUtf8(obs_source_get_name(t));
		obs_source_release(t);
	}
	return name;
}

// A timer's speed as the operator reads it: "+10%", "−5%"; empty at real time.
QString speedText(const Timer &t)
{
	if (!t.controllable() || t.ratePercent == 100)
		return {};
	const int delta = t.ratePercent - 100;
	return (delta > 0 ? QStringLiteral("+%1%") : QStringLiteral("\u2212%1%")).arg(std::abs(delta));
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
		// The suite's list row, the same in every panel: 28 px; the selected row with the panel's
		// raised background and a 1 px accent border, whether the list has the focus or not (macOS's
		// own focus ring changes colour with the focus); a 6 px state dot 10 px from the edge; the
		// text 24 px from the edge.
		p->save();
		p->setRenderHint(QPainter::Antialiasing);
		if (option.state & QStyle::State_Selected) {
			p->setPen(QPen(look::accent, 1));
			p->setBrush(look::surfaceHigh);
			p->drawRoundedRect(QRectF(option.rect).adjusted(1.5, 1.5, -1.5, -1.5), 4, 4);
		}
		p->restore();
		const Timer *t = controller_ ? controller_->project().find(index.data(Qt::UserRole).toString()) : nullptr;
		if (!t)
			return;
		const Now now = controller_->now();
		const QRect area = option.rect.adjusted(10, 0, -10, 0);
		p->save();
		p->setRenderHint(QPainter::Antialiasing);
		const auto &project = controller_->project();
		const bool onAir = t->id == project.onAirId;
		const bool ready = !onAir && t->id == project.selectedId;
		if (onAir || ready) {
			p->setPen(Qt::NoPen);
			p->setBrush(onAir ? look::onAir : look::pending);
			p->drawEllipse(QRectF(area.left(), option.rect.center().y() - 2.5, 6, 6));
		}
		QFont timeFont = option.font;
		timeFont.setBold(true);
		timeFont.setPointSizeF(option.font.pointSizeF() * 1.25);
		const QString time = t->display(now);
		const int timeWidth = QFontMetrics(timeFont).horizontalAdvance(time);
		// Running: a green play mark; paused: two orange bars.
		const int markWidth = t->controllable() && t->started() ? 14 : 0;
		// A speed other than real time, in orange before the mark: for the operator only, the
		// source never shows it.
		const QString rate = speedText(*t);
		QFont rateFont = option.font;
		rateFont.setBold(true);
		rateFont.setPointSizeF(option.font.pointSizeF() * 0.85);
		const int rateWidth = rate.isEmpty() ? 0 : QFontMetrics(rateFont).horizontalAdvance(rate) + 8;
		if (!rate.isEmpty()) {
			p->setFont(rateFont);
			p->setPen(look::pending);
			const QRect rateRect(area.right() - timeWidth - 12 - markWidth - rateWidth, area.top(), rateWidth, area.height());
			p->drawText(rateRect, Qt::AlignVCenter | Qt::AlignLeft, rate);
		}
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
		const QRect nameRect = area.adjusted(14, 0, -timeWidth - 12 - markWidth - rateWidth, 0); // Text at 24 px.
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
		size.setHeight(28);
		return size;
	}

private:
	QPointer<TimerController> controller_;
};
} // namespace

// The transition under way, red on the panel's track, as in QuickOverlay. Drawn here: macOS draws
// a QProgressBar natively, in the system's accent colour, whatever the style sheet says.
class TakeBar : public QWidget {
public:
	using QWidget::QWidget;
	void setValue(float value)
	{
		if (value == value_)
			return;
		value_ = value;
		update();
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(Qt::NoPen);
		p.setBrush(look::surfaceHigh);
		p.drawRoundedRect(QRectF(rect()), 1, 1);
		p.setBrush(look::onAir);
		p.drawRoundedRect(QRectF(0, 0, width() * value_, height()), 1, 1);
	}

private:
	float value_ = 0.0f;
};

TimerDock::TimerDock(TimerController *controller, QWidget *parent) : QWidget(parent), controller_(controller)
{
	setObjectName("timeManager");
	setAttribute(Qt::WA_StyledBackground);
	setStyleSheet(look::styleSheet());

	auto *column = new QVBoxLayout(this);
	column->setContentsMargins(8, 6, 8, 8);
	column->setSpacing(6);

	// The header, as QuickOverlay's: on the left what prepares the selected timer (back to the
	// start, a minute less, a minute more), on the right the panel's own commands: information,
	// the Scaletta (the timers as a table), the style editor. Timers are added, edited and removed
	// in the Scaletta or with a right click on the list.
	auto *header = new QHBoxLayout;
	header->setSpacing(6);
	reset_ = look::iconButton(look::icon::reset, text("Dock.Reset.Tip"), QStringLiteral("R"));
	minus_ = look::iconButton(look::icon::minus, text("Dock.Minus.Tip"), QStringLiteral("-"));
	plus_ = look::iconButton(look::icon::plus, text("Dock.Plus.Tip"), QStringLiteral("+"));
	auto *about = look::iconButton(look::icon::info, text("About.Button.Tip"), QStringLiteral("i"));
	about->setObjectName("about");
	auto *table = look::iconButton(look::icon::lists, text("Dock.Table.Tip"), QStringLiteral("L"));
	auto *styles = look::iconButton(look::icon::editor, text("Dock.Editor.Tip"), QStringLiteral("S"));
	// The Push Message's bubble, red while the message is on air.
	messageButton_ = look::iconButton(look::icon::message, text("Dock.Message.Button.Tip"), QStringLiteral("M"));
	messageButton_->setObjectName("showMessage");
	header->addWidget(reset_);
	header->addWidget(minus_);
	header->addWidget(plus_);
	header->addWidget(messageButton_);
	header->addStretch(1);
	header->addWidget(about);
	header->addWidget(table);
	header->addWidget(styles);
	column->addLayout(header);

	list_ = new QListWidget(this);
	list_->setItemDelegate(new TimerRowDelegate(controller, list_));
	list_->setUniformItemSizes(true);
	list_->setDragDropMode(QAbstractItemView::InternalMove);
	list_->setDefaultDropAction(Qt::MoveAction);
	list_->setContextMenuPolicy(Qt::CustomContextMenu);
	list_->setToolTip(text("Dock.List.Tip"));
	column->addWidget(list_, 1);


	// The Push Message, out of the way: a small window opened by the bubble in the header, with
	// the text and OBS's eye (grey while hidden, white on red while on air). It closes with a
	// click elsewhere; the bubble stays red while the message is on air.
	messagePopup_ = new QFrame(this, Qt::Popup);
	messagePopup_->setObjectName("messagePopup");
	messagePopup_->setStyleSheet(look::styleSheet() +
				     QStringLiteral("#messagePopup { background: #23242b; border: 1px solid #3f424e; border-radius: 6px; }"));
	auto *popupColumn = new QVBoxLayout(messagePopup_);
	popupColumn->setContentsMargins(8, 6, 8, 8);
	popupColumn->setSpacing(6);
	auto *messageTitle = new QLabel(text("Dock.Message"), messagePopup_);
	messageTitle->setObjectName("sectionTitle");
	popupColumn->addWidget(messageTitle);
	auto *messageRow = new QHBoxLayout;
	messageRow->setSpacing(6);
	message_ = new QLineEdit(messagePopup_);
	message_->setPlaceholderText(text("Dock.Message.Placeholder"));
	message_->setClearButtonEnabled(true);
	message_->setMinimumWidth(240);
	showMessage_ = look::iconButton(look::icon::eye, text("Dock.Message.Show.Tip"), QStringLiteral("o"));
	showMessage_->setParent(messagePopup_);
	showMessage_->setIcon(look::tintedIcon(look::icon::eye, look::muted));
	showMessage_->setObjectName("showMessage");
	// Neither the eye nor the bubble is a checkable button: a checkable button can be flipped by
	// macOS's accessibility (and VoiceOver) without its click, so it showed "on air" while the
	// message was not. The state is the "onAir" style property, set from the message itself.
	messageRow->addWidget(message_, 1);
	messageRow->addWidget(showMessage_);
	popupColumn->addLayout(messageRow);
	connect(messageButton_, &QPushButton::clicked, this, [this] {
		// Under the bubble, inside the screen.
		messagePopup_->adjustSize();
		QPoint at = messageButton_->mapToGlobal(QPoint(0, messageButton_->height() + 4));
		messagePopup_->move(at);
		messagePopup_->show();
		message_->setFocus();
		message_->selectAll();
		refresh();
	});

	// The suite's TAKE row, last and only for putting on air: the TAKE's transition (Follow
	// Program or one of OBS's), which takes the room left, TAKE, and Clear last at the edge, apart.
	// A thin bar under it follows the transition. The same gaps as QuickOverlay's panel: the
	// header, the list and this row 6 px apart.
	auto *air = new QHBoxLayout;
	air->setSpacing(6);
	transition_ = new QComboBox(this);
	transition_->setObjectName("transition");
	transition_->setAccessibleName(text("Dock.Transition.Name"));
	transition_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
	transition_->setMinimumContentsLength(3);
	connect(transition_, &QComboBox::activated, this, [this](int index) {
		if (controller_)
			controller_->setTransition(transition_->itemData(index).toString());
	});
	take_ = new QPushButton(text("Dock.Take"), this);
	take_->setObjectName("take");
	take_->setToolTip(text("Dock.Take.Tip").arg(takeKeys().toString(QKeySequence::NativeText)));
	take_->setMinimumSize(72, 26); // The suite's TAKE: never narrower, never the whole row.
	clear_ = look::iconButton(look::icon::clear, text("Dock.Clear.Tip"), QStringLiteral("X"));
	// Right of TAKE, as Continue in QuickOverlay: what acts on what is on air, here its time.
	start_ = look::iconButton(look::icon::play, text("Dock.Start.Tip"), QStringLiteral(">"));
	start_->setObjectName("start");
	// One gap, the same between all four.
	air->addWidget(transition_, 1);
	air->addWidget(take_);
	air->addWidget(start_);
	air->addWidget(clear_);
	auto *airColumn = new QVBoxLayout;
	airColumn->setContentsMargins(0, 0, 0, 0);
	airColumn->setSpacing(3);
	airColumn->addLayout(air);
	progress_ = new TakeBar(this);
	progress_->setFixedHeight(3);
	// Its room is kept when hidden, so the panel does not jump at every TAKE.
	auto policy = progress_->sizePolicy();
	policy.setRetainSizeWhenHidden(true);
	progress_->setSizePolicy(policy);
	progress_->hide();
	airColumn->addWidget(progress_);
	column->addLayout(airColumn);
	progressTimer_ = new QTimer(this);
	progressTimer_->setInterval(30);
	connect(progressTimer_, &QTimer::timeout, this, [this] {
		const float progress = renderer_ ? renderer_->progress() : -1.0f;
		progress_->setVisible(progress >= 0.0f);
		progress_->setValue(qMax(0.0f, progress));
		if (progress < 0.0f)
			progressTimer_->stop();
	});

	auto *shortcut = new QShortcut(takeKeys(), this);
	shortcut->setContext(Qt::WidgetWithChildrenShortcut);

	connect(table, &QPushButton::clicked, this, [this] { showTable(); });
	connect(styles, &QPushButton::clicked, this, &TimerDock::showEditor);
	connect(about, &QPushButton::clicked, this, &TimerDock::showAbout);
	connect(reset_, &QPushButton::clicked, controller, &TimerController::resetSelected);
	connect(minus_, &QPushButton::clicked, controller, &TimerController::removeMinuteSelected);
	connect(plus_, &QPushButton::clicked, controller, &TimerController::addMinuteSelected);
	connect(start_, &QPushButton::clicked, controller, &TimerController::toggleOnAir);
	connect(take_, &QPushButton::clicked, controller, &TimerController::take);
	connect(clear_, &QPushButton::clicked, controller, &TimerController::clear);
	connect(shortcut, &QShortcut::activated, controller, &TimerController::take);
	connect(list_, &QListWidget::currentRowChanged, this, [this](int row) {
		if (controller_ && row >= 0 && row < controller_->project().timers.size())
			controller_->select(controller_->project().timers[row].id);
	});
	// A double click shows the timer's row in the Scaletta, as in QuickOverlay.
	connect(list_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *row) {
		if (auto *table = showTable())
			table->focusTimer(row->data(Qt::UserRole).toString());
	});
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
	connect(showMessage_, &QPushButton::clicked, this, [this, showTyped] {
		if (!controller_)
			return;
		if (controller_->project().message.visible)
			controller_->setMessageVisible(false);
		else
			showTyped();
		refresh();
	});
	connect(controller, &TimerController::stateChanged, this, &TimerDock::refresh);
	connect(controller, &TimerController::transitionChosen, this, &TimerDock::refreshTransition);

	// The times move on their own: repainted ten times a second, so a second never shows late.
	auto *clock = new QTimer(this);
	clock->setInterval(100);
	connect(clock, &QTimer::timeout, this, &TimerDock::tick);
	clock->start();
	refresh();
	refreshTransition();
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
	const Timer *t = controller_->selected();
	const bool controllable = t && t->controllable();
	reset_->setEnabled(controllable && t->started());
	minus_->setEnabled(controllable);
	plus_->setEnabled(controllable);
	// Start and pause: the timer on air, or the selected one when nothing is on air.
	const Timer *run = project.find(controller_->runTargetId());
	const bool runnable = run && run->controllable();
	start_->setEnabled(runnable);
	start_->setIcon(look::lineIcon(runnable && run->running ? look::icon::pause : look::icon::play));
	const QString runTip = text(runnable && run->running ? "Dock.Pause.Tip" : "Dock.Start.Tip").arg(run ? run->name : QString());
	start_->setToolTip(runTip);
	start_->setAccessibleName(runTip);
	take_->setEnabled(controller_->canTake());
	clear_->setEnabled(!project.onAirId.isEmpty());

	const auto &message = project.message;
	// Red while the message is on air; a click on the bubble only opens the small window.
	const QString onAir = message.visible ? QStringLiteral("true") : QStringLiteral("false");
	look::setStyleProperty(showMessage_, "onAir", onAir);
	look::setStyleProperty(messageButton_, "onAir", onAir);
	showMessage_->setIcon(look::tintedIcon(look::icon::eye, message.visible ? QColor(Qt::white) : look::muted));
	messageButton_->setToolTip(message.visible ? text("Dock.Message.OnAir.Tip").arg(message.text)
						   : text("Dock.Message.Button.Tip"));
	const QString tip = text(message.visible ? "Dock.Message.Hide.Tip" : "Dock.Message.Show.Tip");
	showMessage_->setToolTip(tip);
	showMessage_->setAccessibleName(tip);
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
	if (!t)
		return;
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
	// As QuickOverlay's: the item's commands, a new item and the Scaletta; Delete apart; the
	// speed last, for countdown and stopwatch.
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
	connect(menu.addAction(text("Menu.Table")), &QAction::triggered, this, [this, id] {
		if (auto *table = showTable())
			table->focusTimer(id);
	});
	if (!id.isEmpty()) {
		menu.addSeparator();
		auto *remove = menu.addAction(text("Menu.Remove") + QStringLiteral("…")); // "…": it asks first.
		connect(remove, &QAction::triggered, this, [this, id] { removeTimer(id); });
		// Real time, or faster or slower in steps of 5%.
		const Timer *t = controller_->project().find(id);
		if (t && t->controllable()) {
			menu.addSeparator();
			auto *speed = menu.addMenu(text("Menu.Speed"));
			speed->setStyleSheet(look::styleSheet());
			for (int percent = Timer::maxRatePercent; percent >= Timer::minRatePercent; percent -= Timer::rateStepPercent) {
				Timer sample;
				sample.ratePercent = percent;
				auto *choice = speed->addAction(percent == 100 ? text("Menu.Speed.Normal") : speedText(sample));
				choice->setCheckable(true);
				choice->setChecked(t->ratePercent == percent);
				connect(choice, &QAction::triggered, controller_, [c = controller_, id, percent] { c->setRate(id, percent); });
			}
		}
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
	if (!t)
		return;
	if (look::confirm(this, text("Remove.Title"), text("Remove.Text").arg(t->name), text("Common.Delete")) &&
	    controller_)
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

void TimerDock::setRenderer(ChannelHub *renderer)
{
	renderer_ = renderer;
	if (renderer)
		connect(renderer, &ChannelHub::transitionStarted, progressTimer_, [this] { progressTimer_->start(); });
}

void TimerDock::refreshTransition()
{
	if (!controller_)
		return;
	const QString own = controller_->transition();
	const QStringList names = obsTransitions();
	const QString current = obsCurrentTransition();
	// Its own one, while OBS has it; otherwise Follow Program, as the renderer does.
	const bool hasOwn = !own.isEmpty() && names.contains(own);
	const QSignalBlocker block(transition_);
	transition_->clear();
	transition_->addItem(text("Dock.Transition.Follow"), QString());
	transition_->setItemData(0, text("Dock.Transition.Follow.Tip").arg(current), Qt::ToolTipRole);
	for (const auto &name : names)
		transition_->addItem(name, name);
	transition_->setCurrentIndex(hasOwn ? transition_->findData(own) : 0);
	transition_->setToolTip(hasOwn ? text("Dock.Transition.Own.Tip").arg(own)
				       : text("Dock.Transition.Follow.Tip").arg(current));
}

TimerTable *TimerDock::showTable()
{
	if (!controller_)
		return nullptr;
	if (!table_) {
		// A utility window: it stays above OBS while the operator works in the panel.
		auto *dialog = new TimerTable(controller_, window());
		dialog->setWindowFlags(Qt::Tool | Qt::WindowTitleHint | Qt::WindowSystemMenuHint |
				       Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
		dialog->setAttribute(Qt::WA_DeleteOnClose);
		table_ = dialog;
	}
	table_->show();
	table_->raise();
	table_->activateWindow();
	return table_;
}

void TimerDock::shutdown()
{
	progressTimer_->stop();
	delete editor_.data();
	delete table_.data();
}

void TimerDock::showAbout()
{
	std::unique_ptr<QDialog> dialog(about::createDialog(
		this, {QStringLiteral("TimeManager"), QStringLiteral(TIMEMANAGER_VERSION),
		       QStringLiteral(TIMEMANAGER_TESTED_OBS), QString::fromUtf8(obs_get_version_string()),
		       QStringLiteral("https://github.com/YearNorth/time-manager"), look::styleSheet()}));
	dialog->exec();
}

} // namespace timemanager
