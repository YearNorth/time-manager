// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The table's look and behaviour (number to drag, selection boxes, combos in cells) come from
// QuickOverlay's rundown-dialog.cpp.
#include "ui/timer-table.hpp"
#include "controller/timer-controller.hpp"
#include "ui/look.hpp"

#include <obs-module.h>

#include <QApplication>
#include <QComboBox>
#include <QDropEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <functional>

namespace timemanager {

namespace {
QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

enum Column {
	NumberColumn,
	CheckColumn,
	NameColumn,
	KindColumn,
	StyleColumn,
	TimeColumn,
	WarningColumn,
	DangerColumn,
	OvertimeColumn,
	StartColumn,
	FormatColumn,
	ColumnCount
};

// Rows move by dragging their number: the drop tells where, the table moves nothing itself, and
// the timers' order comes back with the rebuild.
class Table final : public QTableWidget {
public:
	std::function<void(int from, int to)> moved;

protected:
	void startDrag(Qt::DropActions actions) override
	{
		if (currentColumn() == NumberColumn)
			QTableWidget::startDrag(actions);
	}
	void dropEvent(QDropEvent *event) override
	{
		const int from = currentRow();
		const QModelIndex target = indexAt(event->position().toPoint());
		int insert = rowCount();
		if (target.isValid())
			insert = dropIndicatorPosition() == QAbstractItemView::BelowItem ? target.row() + 1
											 : target.row();
		const int to = insert > from ? insert - 1 : insert;
		event->setDropAction(Qt::IgnoreAction);
		event->accept();
		if (event->source() == this && from >= 0 && to >= 0 && to < rowCount() && from != to && moved)
			moved(from, to);
	}
};

// A box drawn the same in cells and in the column's title: empty, a filled square (some rows),
// a check mark.
void paintCheck(QPainter *p, const QRect &area, Qt::CheckState state, bool enabled = true)
{
	const qreal side = 14;
	const QRectF box(area.center().x() - side / 2 + 1, area.center().y() - side / 2 + 1, side, side);
	p->save();
	p->setRenderHint(QPainter::Antialiasing);
	if (state == Qt::Checked) {
		p->setPen(Qt::NoPen);
		p->setBrush(enabled ? look::accent : look::faint);
		p->drawRoundedRect(box, 3, 3);
		QPainterPath mark;
		mark.moveTo(box.left() + side * 0.24, box.top() + side * 0.52);
		mark.lineTo(box.left() + side * 0.43, box.top() + side * 0.71);
		mark.lineTo(box.left() + side * 0.77, box.top() + side * 0.31);
		p->setPen(QPen(Qt::white, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p->setBrush(Qt::NoBrush);
		p->drawPath(mark);
	} else {
		p->setPen(QPen(enabled ? look::muted : look::faint, 1.2));
		p->setBrush(look::surfaceHigh);
		p->drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
		if (state == Qt::PartiallyChecked) {
			p->setPen(Qt::NoPen);
			p->setBrush(look::accent);
			p->drawRoundedRect(box.adjusted(3.5, 3.5, -3.5, -3.5), 1.5, 1.5);
		}
	}
	p->restore();
}

// Cells with a box: ticked with a click anywhere in the cell.
class CheckDelegate final : public QStyledItemDelegate {
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
	{
		QStyleOptionViewItem opt(option);
		initStyleOption(&opt, index);
		opt.features &= ~QStyleOptionViewItem::HasCheckIndicator;
		opt.text.clear();
		const QWidget *w = option.widget;
		(w ? w->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &opt, p, w);
		if (index.data(Qt::CheckStateRole).isValid())
			paintCheck(p, option.rect, Qt::CheckState(index.data(Qt::CheckStateRole).toInt()),
				   index.flags() & Qt::ItemIsUserCheckable);
	}

protected:
	bool editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &,
			 const QModelIndex &index) override
	{
		if (!(index.flags() & Qt::ItemIsUserCheckable))
			return false;
		bool toggle = false;
		if (event->type() == QEvent::MouseButtonRelease)
			toggle = static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton;
		else if (event->type() == QEvent::KeyPress)
			toggle = static_cast<QKeyEvent *>(event)->key() == Qt::Key_Space;
		else if (event->type() == QEvent::MouseButtonDblClick)
			return true;
		if (!toggle)
			return false;
		const auto state = Qt::CheckState(index.data(Qt::CheckStateRole).toInt());
		return model->setData(index, state == Qt::Checked ? Qt::Unchecked : Qt::Checked, Qt::CheckStateRole);
	}
};

// The column titles, with the selection's box over the selection column.
class CheckHeader final : public QHeaderView {
public:
	CheckHeader() : QHeaderView(Qt::Horizontal) {}
	std::function<Qt::CheckState()> state;
	std::function<void()> clicked;

protected:
	void paintSection(QPainter *p, const QRect &rect, int logicalIndex) const override
	{
		p->save();
		QHeaderView::paintSection(p, rect, logicalIndex);
		p->restore();
		if (logicalIndex == CheckColumn && state)
			paintCheck(p, rect, state());
	}
	void mousePressEvent(QMouseEvent *event) override
	{
		if (event->button() == Qt::LeftButton && logicalIndexAt(event->position().toPoint()) == CheckColumn) {
			if (clicked)
				clicked();
			return;
		}
		QHeaderView::mousePressEvent(event);
	}
	void mouseDoubleClickEvent(QMouseEvent *event) override
	{
		if (event->button() == Qt::LeftButton && logicalIndexAt(event->position().toPoint()) == CheckColumn) {
			if (clicked)
				clicked();
			return;
		}
		QHeaderView::mouseDoubleClickEvent(event);
	}
};

// The definitions the table shows (not the run state): it is rebuilt only when they change.
QByteArray signature(const Project &p)
{
	QByteArray s;
	for (const auto &st : p.styles)
		s += '\x1e' + st.id.toUtf8() + '\x1f' + st.name.toUtf8();
	for (const auto &t : p.timers)
		s += '\x1c' + t.id.toUtf8() + '\x1f' + t.name.toUtf8() + '\x1f' + QByteArray::number(int(t.kind)) + '\x1f' +
		     t.styleId.toUtf8() + '\x1f' + QByteArray::number(t.durationMs) + '\x1f' +
		     t.target.toString().toUtf8() + '\x1f' + QByteArray::number(t.warningMs) + '\x1f' +
		     QByteArray::number(t.dangerMs) + (t.overtime ? "o" : "-") + (t.startOnTake ? "s" : "-") +
		     QByteArray::number(int(t.format));
	return s;
}

QString durationText(qint64 ms)
{
	return formatDuration(ms, TimeFormat::Auto, false);
}

QString timeOfDayText(const QTime &time)
{
	return time.toString(time.second() ? QStringLiteral("HH:mm:ss") : QStringLiteral("HH:mm"));
}

bool limitKind(TimerKind kind)
{
	return kind == TimerKind::Countdown || kind == TimerKind::Target;
}

bool runKind(TimerKind kind)
{
	return kind == TimerKind::Countdown || kind == TimerKind::CountUp;
}
} // namespace

TimerTable::TimerTable(TimerController *controller, QWidget *parent) : QDialog(parent), controller_(controller)
{
	setWindowTitle(text("Table.Title"));
	setStyleSheet(look::styleSheet() + QStringLiteral(R"(
QTableWidget { background: #1c1d23; gridline-color: #2d2f37; border: 1px solid #3f424e; border-radius: 4px; selection-background-color: #383b45; selection-color: #e9eaf0; }
QTableWidget QComboBox { border: 0; border-radius: 0; background: transparent; padding: 0 4px; min-height: 0; }
QHeaderView { background: #1c1d23; border: 0; }
QHeaderView::section { background: #23242b; color: #a0a3b4; border: 0; border-right: 1px solid #2d2f37; border-bottom: 1px solid #3f424e; padding: 4px 6px; font-weight: 600; }
QPushButton:disabled { color: #6e7180; background: #292a31; border-color: #363842; }
)"));
	setModal(false);
	setWindowFlag(Qt::WindowContextHelpButtonHint, false);
	resize(1180, 460);

	// ---- Toolbar: rows
	auto *addRowButton = look::iconButton(look::icon::rowAdd, text("Table.AddRow.Tip"), QStringLiteral("+"));
	removeRows_ = look::iconButton(look::icon::rowRemove, text("Table.RemoveRows.Tip"), QStringLiteral("-"));
	auto *status = new QLabel;
	status->setObjectName("muted");
	auto *top = new QHBoxLayout;
	top->setSpacing(6);
	top->addWidget(addRowButton);
	top->addWidget(removeRows_);
	top->addSpacing(8);
	top->addWidget(status, 1);

	// ---- Table
	auto *table = new Table;
	table_ = table;
	auto *header = new CheckHeader;
	table_->setHorizontalHeader(header);
	header->state = [this] {
		const int count = int(checkedTimers().size());
		if (count == 0)
			return Qt::Unchecked;
		return count >= table_->rowCount() ? Qt::Checked : Qt::PartiallyChecked;
	};
	header->clicked = [this] {
		const bool all = table_->rowCount() > 0 && checkedTimers().size() >= table_->rowCount();
		checked_.clear();
		updating_ = true;
		for (int r = 0; r < table_->rowCount(); ++r) {
			if (!all)
				checked_.insert(timerAt(r));
			if (auto *check = table_->item(r, CheckColumn))
				check->setCheckState(all ? Qt::Unchecked : Qt::Checked);
		}
		updating_ = false;
		refreshSelection();
	};
	auto *checks = new CheckDelegate(table_);
	for (int c : {int(CheckColumn), int(OvertimeColumn), int(StartColumn)})
		table_->setItemDelegateForColumn(c, checks);
	table_->verticalHeader()->hide();
	table_->setDragEnabled(true);
	table_->setDragDropMode(QAbstractItemView::InternalMove);
	table_->setDefaultDropAction(Qt::MoveAction);
	table_->setDragDropOverwriteMode(false);
	table_->setDropIndicatorShown(true);
	table->moved = [this](int from, int to) {
		QTimer::singleShot(0, controller_, [c = controller_, from, to] {
			if (c)
				c->moveTimer(from, to);
		});
	};
	table_->setSelectionBehavior(QAbstractItemView::SelectItems);
	table_->setContextMenuPolicy(Qt::CustomContextMenu);
	table_->horizontalHeader()->setStretchLastSection(true);
	table_->horizontalHeader()->setHighlightSections(false);

	auto *hint = new QLabel(text("Table.Hint"));
	hint->setObjectName("muted");
	hint->setWordWrap(true);
	auto *close = new QPushButton(text("Table.Close"));
	close->setAutoDefault(false);
	auto *bottom = new QHBoxLayout;
	bottom->addWidget(hint, 1);
	bottom->addWidget(close);

	auto *column = new QVBoxLayout(this);
	column->setContentsMargins(10, 10, 10, 10);
	column->setSpacing(8);
	column->addLayout(top);
	column->addWidget(table_, 1);
	column->addLayout(bottom);

	connect(addRowButton, &QPushButton::clicked, this, &TimerTable::addRow);
	connect(removeRows_, &QPushButton::clicked, this, [this] {
		QStringList ids = checkedTimers();
		if (ids.isEmpty() && !timerAt(table_->currentRow()).isEmpty())
			ids.append(timerAt(table_->currentRow()));
		removeRows(ids);
	});
	connect(close, &QPushButton::clicked, this, &QDialog::close);

	// A cell written or a box ticked.
	connect(table_, &QTableWidget::cellChanged, this, [this, status](int row, int column) {
		if (updating_ || !controller_)
			return;
		const QString id = timerAt(row);
		auto *cell = table_->item(row, column);
		if (!cell)
			return;
		if (column == CheckColumn) {
			if (cell->checkState() == Qt::Checked)
				checked_.insert(id);
			else
				checked_.remove(id);
			refreshSelection();
			return;
		}
		const QString value = cell->text();
		const bool on = cell->checkState() == Qt::Checked;
		const Timer *t = controller_->project().find(id);
		if (!t)
			return;
		std::function<void(Timer &)> change;
		QString error;
		switch (column) {
		case NameColumn:
			if (!value.trimmed().isEmpty())
				change = [name = value.trimmed()](Timer &x) { x.name = name; };
			break;
		case TimeColumn:
			if (t->kind == TimerKind::Target) {
				const QTime time = parseTimeOfDay(value);
				if (time.isValid())
					change = [time](Timer &x) {
						if (x.kind == TimerKind::Target)
							x.target = time;
					};
				else
					error = text("Table.Invalid.Time");
			} else {
				const qint64 ms = parseDuration(value);
				if (ms >= 0)
					change = [ms](Timer &x) {
						if (x.kind == TimerKind::Countdown)
							x.durationMs = ms;
					};
				else
					error = text("Table.Invalid.Duration");
			}
			break;
		case WarningColumn:
		case DangerColumn: {
			const qint64 ms = parseDuration(value);
			if (ms < 0) {
				error = text("Table.Invalid.Duration");
				break;
			}
			if (column == WarningColumn)
				change = [ms](Timer &x) { x.warningMs = ms; };
			else
				change = [ms](Timer &x) { x.dangerMs = ms; };
			break;
		}
		case OvertimeColumn:
			change = [on](Timer &x) { x.overtime = on; };
			break;
		case StartColumn:
			change = [on](Timer &x) { x.startOnTake = on; };
			break;
		default:
			break;
		}
		status->setText(error);
		if (change) {
			// The name is the row's own; any other value goes to the selection, if the row is in it.
			const QStringList ids = column == NameColumn ? QStringList{id} : targetsFor(id);
			QTimer::singleShot(0, this, [this, ids, change] {
				if (controller_)
					controller_->editTimers(ids, change);
			});
		} else {
			shown_.clear(); // Back to what the timer has.
			QTimer::singleShot(0, this, &TimerTable::rebuild);
		}
	});
	connect(table_, &QTableWidget::currentCellChanged, this, [this] { refreshSelection(); });
	connect(table_, &QWidget::customContextMenuRequested, this, &TimerTable::showCellMenu);
	connect(controller, &TimerController::stateChanged, this, &TimerTable::rebuild);
	rebuild();
}

QString TimerTable::timerAt(int row) const
{
	const auto *number = table_->item(row, NumberColumn);
	return number ? number->data(Qt::UserRole).toString() : QString();
}

QStringList TimerTable::checkedTimers() const
{
	QStringList ids;
	if (controller_)
		for (const auto &t : controller_->project().timers)
			if (checked_.contains(t.id))
				ids.append(t.id);
	return ids;
}

QStringList TimerTable::targetsFor(const QString &timerId) const
{
	return checked_.contains(timerId) ? checkedTimers() : QStringList{timerId};
}

void TimerTable::refreshSelection()
{
	table_->horizontalHeader()->viewport()->update();
	removeRows_->setEnabled(controller_ && controller_->project().timers.size() > 1 &&
				(!checkedTimers().isEmpty() || !timerAt(table_->currentRow()).isEmpty()));
}

void TimerTable::rebuild()
{
	if (!controller_)
		return;
	const Project &project = controller_->project();
	QSet<QString> alive;
	for (const auto &t : project.timers)
		alive.insert(t.id);
	checked_ &= alive;
	const QByteArray now = signature(project);
	if (now == shown_) {
		refreshSelection();
		return;
	}
	shown_ = now;
	const QString current = timerAt(table_->currentRow());
	const int currentColumn = table_->currentColumn();
	updating_ = true;
	table_->setRowCount(0); // Also forgets a dragged order: the timers' is the order.
	table_->setColumnCount(ColumnCount);
	table_->setRowCount(int(project.timers.size()));
	table_->setHorizontalHeaderLabels(
		{QStringLiteral("#"), QString(), text("Timer.Name"), text("Timer.Kind"), text("Timer.Style"),
		 text("Table.Time"), text("Timer.Warning"), text("Timer.Danger"), text("Timer.Overtime"),
		 text("Timer.StartOnTake"), text("Timer.Format")});
	table_->horizontalHeaderItem(CheckColumn)->setToolTip(text("Table.Check.Tip"));
	table_->horizontalHeaderItem(TimeColumn)->setToolTip(text("Table.Time.Tip"));
	table_->horizontalHeaderItem(WarningColumn)->setToolTip(text("Timer.Warning.Tip"));
	table_->horizontalHeaderItem(DangerColumn)->setToolTip(text("Timer.Danger.Tip"));
	table_->horizontalHeaderItem(OvertimeColumn)->setToolTip(text("Timer.Overtime.Check"));
	table_->horizontalHeaderItem(StartColumn)->setToolTip(text("Timer.StartOnTake.Check"));

	// A change from a combo: applied after its signal, as the rebuild replaces the combo.
	auto later = [this](std::function<void()> apply) {
		QTimer::singleShot(0, this, [this, apply] {
			if (controller_)
				apply();
		});
	};
	auto combo = [] {
		auto *box = new QComboBox;
		box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		box->setMinimumContentsLength(6);
		return box;
	};
	const QColor unused(0x16, 0x17, 0x1C);
	// A cell the timer's kind does not use: greyed and not editable.
	auto grey = [&](QTableWidgetItem *cell) {
		cell->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
		cell->setBackground(unused);
		cell->setForeground(look::faint);
		cell->setToolTip(text("Table.Unused.Tip"));
	};

	for (int row = 0; row < project.timers.size(); ++row) {
		const Timer &t = project.timers[row];
		const QString id = t.id;
		auto *number = new QTableWidgetItem(QString::number(row + 1));
		number->setData(Qt::UserRole, id);
		number->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
		number->setTextAlignment(Qt::AlignCenter);
		number->setForeground(look::muted);
		number->setToolTip(text("Table.Order.Tip"));
		table_->setItem(row, NumberColumn, number);

		auto *check = new QTableWidgetItem;
		check->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
		check->setCheckState(checked_.contains(id) ? Qt::Checked : Qt::Unchecked);
		table_->setItem(row, CheckColumn, check);

		table_->setItem(row, NameColumn, new QTableWidgetItem(t.name));

		auto *kind = combo();
		kind->addItem(text("Timer.Kind.Countdown"), int(TimerKind::Countdown));
		kind->addItem(text("Timer.Kind.CountUp"), int(TimerKind::CountUp));
		kind->addItem(text("Timer.Kind.Target"), int(TimerKind::Target));
		kind->addItem(text("Timer.Kind.Clock"), int(TimerKind::Clock));
		kind->setCurrentIndex(kind->findData(int(t.kind)));
		table_->setCellWidget(row, KindColumn, kind);
		connect(kind, &QComboBox::activated, this, [this, kind, id, later](int index) {
			const auto value = TimerKind(kind->itemData(index).toInt());
			const QStringList ids = targetsFor(id);
			later([this, ids, value] { controller_->editTimers(ids, [value](Timer &x) { x.kind = value; }); });
		});

		auto *style = combo();
		for (const auto &s : project.styles)
			style->addItem(s.name, s.id);
		const Style *own = project.styleOf(t);
		style->setCurrentIndex(qMax(0, style->findData(own ? own->id : QString())));
		table_->setCellWidget(row, StyleColumn, style);
		connect(style, &QComboBox::activated, this, [this, style, id, later](int index) {
			const QString value = style->itemData(index).toString();
			const QStringList ids = targetsFor(id);
			later([this, ids, value] { controller_->editTimers(ids, [value](Timer &x) { x.styleId = value; }); });
		});

		auto *time = new QTableWidgetItem(t.kind == TimerKind::Countdown ? durationText(t.durationMs)
						  : t.kind == TimerKind::Target  ? timeOfDayText(t.target)
										 : QStringLiteral("—"));
		if (t.kind == TimerKind::CountUp || t.kind == TimerKind::Clock)
			grey(time);
		table_->setItem(row, TimeColumn, time);

		auto *warning = new QTableWidgetItem(durationText(t.warningMs));
		auto *danger = new QTableWidgetItem(durationText(t.dangerMs));
		auto *overtime = new QTableWidgetItem;
		overtime->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
		overtime->setCheckState(t.overtime ? Qt::Checked : Qt::Unchecked);
		if (!limitKind(t.kind))
			for (auto *cell : {warning, danger, overtime})
				grey(cell);
		table_->setItem(row, WarningColumn, warning);
		table_->setItem(row, DangerColumn, danger);
		table_->setItem(row, OvertimeColumn, overtime);

		auto *start = new QTableWidgetItem;
		start->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
		start->setCheckState(t.startOnTake ? Qt::Checked : Qt::Unchecked);
		if (!runKind(t.kind))
			grey(start);
		table_->setItem(row, StartColumn, start);

		auto *format = combo();
		format->addItem(text("Table.Format.Auto"), int(TimeFormat::Auto));
		format->addItem(QStringLiteral("mm:ss"), int(TimeFormat::MinutesSeconds));
		format->addItem(QStringLiteral("h:mm:ss"), int(TimeFormat::HoursMinutesSeconds));
		format->setCurrentIndex(format->findData(int(t.format)));
		format->setEnabled(t.kind != TimerKind::Clock);
		table_->setCellWidget(row, FormatColumn, format);
		connect(format, &QComboBox::activated, this, [this, format, id, later](int index) {
			const auto value = TimeFormat(format->itemData(index).toInt());
			const QStringList ids = targetsFor(id);
			later([this, ids, value] { controller_->editTimers(ids, [value](Timer &x) { x.format = value; }); });
		});
	}
	// Wide enough for the values and for the titles, which are not cut.
	table_->setColumnWidth(NumberColumn, 36);
	table_->setColumnWidth(CheckColumn, 32);
	table_->setColumnWidth(NameColumn, 160);
	for (int c = KindColumn; c < FormatColumn; ++c) {
		table_->resizeColumnToContents(c);
		const int title = table_->horizontalHeader()->fontMetrics().horizontalAdvance(
					  table_->horizontalHeaderItem(c)->text()) +
				  24; // The title's padding.
		table_->setColumnWidth(c, qMax(qMax(table_->columnWidth(c), title), c == KindColumn ? 160 : 80));
	}
	updating_ = false;
	for (int r = 0; r < table_->rowCount(); ++r)
		if (timerAt(r) == current)
			table_->setCurrentCell(r, qMax(0, currentColumn));
	refreshSelection();
}

void TimerTable::focusTimer(const QString &timerId)
{
	rebuild();
	for (int r = 0; r < table_->rowCount(); ++r)
		if (timerAt(r) == timerId) {
			table_->setCurrentCell(r, NameColumn);
			table_->scrollToItem(table_->item(r, NameColumn));
			return;
		}
}

void TimerTable::addRow()
{
	if (!controller_)
		return;
	// After the current row, which becomes the new one; with the current row's style.
	const QString after = timerAt(table_->currentRow());
	if (!after.isEmpty())
		controller_->select(after);
	Timer fresh;
	fresh.name = text("Timer.NewName").arg(controller_->project().timers.size() + 1);
	if (const Timer *t = controller_->selected())
		fresh.styleId = t->styleId;
	controller_->addTimer(fresh);
	focusTimer(controller_->project().selectedId);
	table_->editItem(table_->currentItem());
}

void TimerTable::removeRows(const QStringList &ids)
{
	if (ids.isEmpty() || !controller_)
		return;
	const auto &timers = controller_->project().timers;
	// The last timer stays: at least one row is left.
	if (ids.size() >= timers.size()) {
		QMessageBox::information(this, text("Table.Title"), text("Table.KeepOne"));
		return;
	}
	QString question = text("Table.RemoveRows.Confirm").arg(ids.size());
	if (ids.size() == 1)
		if (const Timer *t = controller_->project().find(ids.first()))
			question = text("Remove.Text").arg(t->name);
	QMessageBox box(QMessageBox::Question, text("Table.Title"), question, QMessageBox::Yes | QMessageBox::Cancel,
			this);
	box.setStyleSheet(look::styleSheet());
	box.setDefaultButton(QMessageBox::Cancel);
	if (box.exec() != QMessageBox::Yes || !controller_)
		return;
	for (const auto &id : ids) {
		checked_.remove(id);
		controller_->removeTimer(id);
	}
}

void TimerTable::showCellMenu(const QPoint &at)
{
	if (!controller_)
		return;
	const int row = table_->rowAt(at.y());
	const QString id = timerAt(row);
	QMenu menu(this);
	menu.setStyleSheet(look::styleSheet());
	connect(menu.addAction(text("Menu.New")), &QAction::triggered, this, &TimerTable::addRow);
	if (!id.isEmpty()) {
		connect(menu.addAction(text("Menu.Duplicate")), &QAction::triggered, controller_,
			[c = controller_, id] { c->duplicateTimer(id); });
		auto *up = menu.addAction(text("Menu.MoveUp"));
		up->setEnabled(row > 0);
		connect(up, &QAction::triggered, controller_, [c = controller_, row] { c->moveTimer(row, row - 1); });
		auto *down = menu.addAction(text("Menu.MoveDown"));
		down->setEnabled(row + 1 < table_->rowCount());
		connect(down, &QAction::triggered, controller_, [c = controller_, row] { c->moveTimer(row, row + 1); });
		menu.addSeparator();
		auto *remove = menu.addAction(text("Menu.Remove"));
		remove->setEnabled(controller_->project().timers.size() > 1);
		connect(remove, &QAction::triggered, this, [this, id] { removeRows(targetsFor(id)); });
	}
	menu.exec(table_->viewport()->mapToGlobal(at));
}

} // namespace timemanager
