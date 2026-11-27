// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The style editor, on the model of QuickOverlay's: not modal, it stays open beside OBS during the
// show. A style is chosen (or copied, renamed, removed); its four elements (time, timer name,
// message, clock) are shown or hidden, placed with the mouse in the preview or with numbers, and
// given font, size, alignment and colours. Every change applies at once to the sources.
#pragma once

#include "model/timer.hpp"
#include "obs/element-scene.hpp"

#include <obs.h>

#include <QDialog>
#include <QPointer>

#include <functional>

class QCheckBox;
class QComboBox;
class QFontComboBox;
class QFormLayout;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace timemanager {

class StylePreview;
class TimerController;

class StyleEditor : public QDialog {
	Q_OBJECT

public:
	StyleEditor(TimerController *controller, const QString &styleId, QWidget *parent = nullptr);
	~StyleEditor() override;
	void showStyle(const QString &styleId);
	// Closing: the preview stops drawing now; the window goes a little later.
	void retirePreview();

private:
	const Style *currentStyle() const;
	void refresh();
	void loadElement();
	void edit(const std::function<void(Style &)> &change);
	void editElement(const std::function<void(Element &)> &change);
	void chooseColor(QString Element::*field);
	void newStyle();
	void removeStyle();

	QPointer<TimerController> controller_;
	QString styleId_;
	int element_ = int(ElementKind::Time);
	bool loading_ = false;
	// The preview: the selected timer in the style being edited, built as TAKE builds it.
	obs_scene_t *previewScene_ = nullptr;
	scenes::SourceCache previewCache_;
	scenes::Built previewBuilt_;
	void rebuildPreview();

	QComboBox *styles_ = nullptr;
	QPushButton *remove_ = nullptr;
	QLineEdit *name_ = nullptr;
	QListWidget *elements_ = nullptr;
	QFormLayout *form_ = nullptr;
	QSpinBox *x_ = nullptr;
	QSpinBox *y_ = nullptr;
	QSpinBox *w_ = nullptr;
	QSpinBox *h_ = nullptr;
	QFontComboBox *font_ = nullptr;
	QSpinBox *size_ = nullptr;
	QCheckBox *bold_ = nullptr;
	QComboBox *align_ = nullptr;
	QPushButton *color_ = nullptr;
	QPushButton *warning_ = nullptr;
	QPushButton *danger_ = nullptr;
	QPushButton *overtime_ = nullptr;
	QCheckBox *seconds_ = nullptr;
	StylePreview *preview_ = nullptr;
};

} // namespace timemanager
