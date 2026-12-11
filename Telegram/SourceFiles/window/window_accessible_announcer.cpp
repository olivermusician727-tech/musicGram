/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "window/window_accessible_announcer.h"

#include "core/application.h"
#include "mainwindow.h"
#include "ui/rp_widget.h"
#include "ui/screen_reader_mode.h"
#include "window/window_controller.h"

#include <QAccessible>
#include <QtCore/QPointer>

namespace Window {
namespace {

class LiveRegionNode final : public Ui::RpWidget {
public:
	explicit LiveRegionNode(not_null<QWidget*> parent)
	: RpWidget(parent) {
		setObjectName(u"AccessibleLiveRegion"_q);
		setAttribute(Qt::WA_TransparentForMouseEvents);
		setFocusPolicy(Qt::NoFocus);
		resize(1, 1);
		move(0, 0);
		lower();
		show();
	}

	QAccessible::Role accessibilityRole() override {
		return QAccessible::Role::AlertMessage;
	}

	QString accessibilityName() override {
		return _text;
	}

	void announce(const QString &text) {
		if (text.isEmpty()) {
			return;
		}
		_text = text;
		setAccessibleName(text);
		accessibilityNameChanged();
		QAccessibleEvent event(this, QAccessible::Alert);
		QAccessible::updateAccessibility(&event);
	}

private:
	QString _text;

};

[[nodiscard]] LiveRegionNode *EnsureLiveRegion(QWidget *context) {
	auto target = context ? context->window() : nullptr;
	if (!target) {
		if (const auto window = Core::App().activeWindow()) {
			target = window->widget().get();
		} else if (const auto primary = Core::App().activePrimaryWindow()) {
			target = primary->widget().get();
		}
	}
	if (!target) {
		return nullptr;
	}
	if (const auto existing = target->findChild<QWidget*>(
			u"AccessibleLiveRegion"_q,
			Qt::FindDirectChildrenOnly)) {
		return static_cast<LiveRegionNode*>(existing);
	}
	return new LiveRegionNode(target);
}

} // namespace

void AnnounceAccessibleAlert(const QString &text) {
	AnnounceAccessibleAlert(nullptr, text);
}

void AnnounceAccessibleAlert(QWidget *context, const QString &text) {
	if (text.isEmpty()
		|| (!QAccessible::isActive() && !Ui::ScreenReaderModeActive())) {
		return;
	}
	if (const auto node = EnsureLiveRegion(context)) {
		node->announce(text);
	}
}

} // namespace Window
