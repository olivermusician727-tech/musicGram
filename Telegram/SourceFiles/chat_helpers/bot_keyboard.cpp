/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "chat_helpers/bot_keyboard.h"

#include "api/api_bot.h"
#include "core/click_handler_types.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "history/history.h"
#include "history/history_item_components.h"
#include "main/main_session.h"
#include "ui/chat/chat_style_radius.h"
#include "ui/cached_round_corners.h"
#include "ui/painter.h"
#include "ui/round_rect.h"
#include "ui/ui_utility.h"
#include "window/window_session_controller.h"

#include "styles/style_chat.h"
#include "styles/style_widgets.h"

#include <QtGui/QFocusEvent>
#include <QtGui/QKeyEvent>

#include <cmath>

namespace {

const auto kBotKeyboardRounding = Ui::BubbleRounding{
	Ui::BubbleCornerRounding::Large,
	Ui::BubbleCornerRounding::Large,
	Ui::BubbleCornerRounding::Large,
	Ui::BubbleCornerRounding::Large,
};

class Style : public ReplyKeyboard::Style {
public:
	Style(
		not_null<BotKeyboard*> parent,
		const style::BotKeyboardButton &st);

	Images::CornersMaskRef buttonRounding(
		Ui::BubbleRounding outer,
		RectParts sides) const override;

	const style::TextStyle &textStyle() const override;
	void repaint(not_null<const HistoryItem*> item) const override;

protected:
	void paintButtonBg(
		QPainter &p,
		const Ui::ChatStyle *st,
		const QRect &rect,
		HistoryMessageMarkupButton::Color color,
		Ui::BubbleRounding rounding,
		float64 howMuchOver) const override;
	void paintButtonStart(
		QPainter &p,
		const Ui::ChatStyle *st,
		HistoryMessageMarkupButton::Color color) const override;
	void paintButtonIcon(
		QPainter &p,
		const Ui::ChatStyle *st,
		const QRect &rect,
		int outerWidth,
		HistoryMessageMarkupButton::Type type) const override;
	void paintButtonLoading(
		QPainter &p,
		const Ui::ChatStyle *st,
		const QRect &rect,
		HistoryMessageMarkupButton::Color color,
		int outerWidth,
		Ui::BubbleRounding rounding) const override;
	int minButtonWidth(HistoryMessageMarkupButton::Type type) const override;

private:
	not_null<BotKeyboard*> _parent;

};

Style::Style(
	not_null<BotKeyboard*> parent,
	const style::BotKeyboardButton &st)
: ReplyKeyboard::Style(st), _parent(parent) {
}

void Style::paintButtonStart(
		QPainter &p,
		const Ui::ChatStyle *st,
		HistoryMessageMarkupButton::Color color) const {
	using Color = HistoryMessageMarkupButton::Color;
	p.setPen((color == Color::Normal) ? st::botKbColor : st::white);
	p.setFont(st::botKbStyle.font);
}

const style::TextStyle &Style::textStyle() const {
	return st::botKbStyle;
}

void Style::repaint(not_null<const HistoryItem*> item) const {
	_parent->update();
}

Images::CornersMaskRef Style::buttonRounding(
		Ui::BubbleRounding outer,
		RectParts sides) const {
	using namespace Images;
	using namespace Ui;
	using Radius = CachedCornerRadius;
	using Corner = BubbleCornerRounding;
	auto result = CornersMaskRef(CachedCornersMasks(Radius::BubbleSmall));
	const auto &large = CachedCornersMasks(Radius::BubbleLarge);
	const auto round = [&](
			RectPart vertSide,
			RectPart horizSide,
			int index) {
		if ((sides & vertSide)
			&& (sides & horizSide)
			&& (outer[index] == Corner::Large)) {
			result.p[index] = &large[index];
		}
	};
	round(RectPart::Top, RectPart::Left, kTopLeft);
	round(RectPart::Top, RectPart::Right, kTopRight);
	round(RectPart::Bottom, RectPart::Left, kBottomLeft);
	round(RectPart::Bottom, RectPart::Right, kBottomRight);
	return result;
}

void Style::paintButtonBg(
		QPainter &p,
		const Ui::ChatStyle *st,
		const QRect &rect,
		HistoryMessageMarkupButton::Color color,
		Ui::BubbleRounding rounding,
		float64 howMuchOver) const {
	using Color = HistoryMessageMarkupButton::Color;
	using Corner = Ui::BubbleCornerRounding;
	const auto bg = (color == Color::Normal)
		? st::botKbBg->c
		: (color == Color::Primary)
		? st::botKbPrimaryBg->c
		: (color == Color::Danger)
		? st::botKbDangerBg->c
		: st::botKbSuccessBg->c;
	auto hq = PainterHighQualityEnabler(p);
	p.setPen(Qt::NoPen);
	p.setBrush(bg);
	const auto large = Ui::BubbleRadiusLarge();
	const auto small = Ui::BubbleRadiusSmall();
	const auto radius = [&](int index) {
		return (rounding[index] == Corner::Large) ? large : small;
	};
	const auto tl = radius(0);
	const auto tr = radius(1);
	const auto bl = radius(2);
	const auto br = radius(3);
	if ((tl == tr) && (tl == bl) && (tl == br)) {
		p.drawRoundedRect(rect, tl, tl);
	} else {
		p.drawPath(Ui::ComplexRoundedRectPath(rect, tl, tr, bl, br));
	}
}

void Style::paintButtonIcon(
		QPainter &p,
		const Ui::ChatStyle *st,
		const QRect &rect,
		int outerWidth,
		HistoryMessageMarkupButton::Type type) const {
	// Buttons with icons should not appear here.
}

void Style::paintButtonLoading(
		QPainter &p,
		const Ui::ChatStyle *st,
		const QRect &rect,
		HistoryMessageMarkupButton::Color color,
		int outerWidth,
		Ui::BubbleRounding rounding) const {
	// Buttons with loading progress should not appear here.
}

int Style::minButtonWidth(HistoryMessageMarkupButton::Type type) const {
	int result = 2 * buttonPadding();
	return result;
}

} // namespace

BotKeyboard::BotKeyboard(
	not_null<Window::SessionController*> controller,
	QWidget *parent)
: RpWidget(parent)
, _controller(controller)
, _st(&st::botKbButton) {
	setGeometry(0, 0, _st->margin, st::botKbScroll.deltat);
	_height = st::botKbScroll.deltat;
	setMouseTracking(true);
	setFocusPolicy(Qt::TabFocus);
	setAccessibleName(u"Bot keyboard"_q);

	_controller->session().data().itemRemoved(
	) | rpl::filter([=](not_null<const HistoryItem*> item) {
		return item->fullId() == _wasForMsgId;
	}) | rpl::on_next([=] {
		_maximizeSize = _singleUse = _forceReply = _persistent = false;
		_placeholder = QString();
		_accessibilityFocusedIndex = -1;
		clearSelection();
		_impl = nullptr;
	}, lifetime());
}

void BotKeyboard::paintEvent(QPaintEvent *e) {
	auto p = QPainter(this);

	auto clip = e->rect();
	p.fillRect(clip, st::historyComposeAreaBg);

	if (_impl) {
		int x = rtl() ? st::botKbScroll.width : _st->margin;
		p.translate(x, st::botKbScroll.deltat);
		_impl->paint(
			p,
			nullptr,
			kBotKeyboardRounding,
			width(),
			clip.translated(-x, -st::botKbScroll.deltat),
			_controller->isGifPausedAtLeastFor(Window::GifPauseReason::Any));
	}
}

void BotKeyboard::mousePressEvent(QMouseEvent *e) {
	_lastMousePos = e->globalPos();
	updateSelected();

	ClickHandler::pressed();
}

void BotKeyboard::mouseMoveEvent(QMouseEvent *e) {
	_lastMousePos = e->globalPos();
	updateSelected();
}

void BotKeyboard::mouseReleaseEvent(QMouseEvent *e) {
	_lastMousePos = e->globalPos();
	updateSelected();

	if (ClickHandlerPtr activated = ClickHandler::unpressed()) {
		ActivateClickHandler(window(), activated, {
			e->button(),
			QVariant::fromValue(ClickHandlerContext{
				.sessionWindow = base::make_weak(_controller),
			})
		});
	}
}

void BotKeyboard::enterEventHook(QEnterEvent *e) {
	_lastMousePos = QCursor::pos();
	updateSelected();
}

void BotKeyboard::leaveEventHook(QEvent *e) {
	clearSelection();
}

bool BotKeyboard::moderateKeyActivate(
		int key,
		Fn<ClickContext(FullMsgId)> context) {
	const auto &data = _controller->session().data();

	const auto botCommand = [](int key) {
		if (key == Qt::Key_Q || key == Qt::Key_6) {
			return u"/translate"_q;
		} else if (key == Qt::Key_W || key == Qt::Key_5) {
			return u"/eng"_q;
		} else if (key == Qt::Key_3) {
			return u"/pattern"_q;
		} else if (key == Qt::Key_4) {
			return u"/abuse"_q;
		} else if (key == Qt::Key_0 || key == Qt::Key_E || key == Qt::Key_9) {
			return u"/undo"_q;
		} else if (key == Qt::Key_Plus
				|| key == Qt::Key_QuoteLeft
				|| key == Qt::Key_7) {
			return u"/next"_q;
		} else if (key == Qt::Key_Period
				|| key == Qt::Key_S
				|| key == Qt::Key_8) {
			return u"/stats"_q;
		}
		return QString();
	};

	if (const auto item = data.message(_wasForMsgId)) {
		if (const auto markup = item->Get<HistoryMessageReplyMarkup>()) {
			if (key >= Qt::Key_1 && key <= Qt::Key_2) {
				const auto index = int(key - Qt::Key_1);
				if (!markup->data.rows.empty()
					&& index >= 0
					&& index < int(markup->data.rows.front().size())) {
					Api::ActivateBotCommand(
						context(
							_wasForMsgId).other.value<ClickHandlerContext>(),
						0,
						index);
					return true;
				}
			} else if (const auto user = item->history()->peer->asUser()) {
				if (user->isBot() && item->from() == user) {
					const auto command = botCommand(key);
					if (!command.isEmpty()) {
						_sendCommandRequests.fire({
							.peer = user,
							.command = command,
							.context = item->fullId(),
						});
					}
					return true;
				}
			}
		}
	}
	return false;
}

void BotKeyboard::clickHandlerActiveChanged(const ClickHandlerPtr &p, bool active) {
	if (!_impl) return;
	_impl->clickHandlerActiveChanged(p, active);
}

void BotKeyboard::clickHandlerPressedChanged(const ClickHandlerPtr &p, bool pressed) {
	if (!_impl) return;
	_impl->clickHandlerPressedChanged(p, pressed, kBotKeyboardRounding);
}

bool BotKeyboard::updateMarkup(HistoryItem *to, bool force) {
	if (!to || !to->definesReplyKeyboard()) {
		if (_wasForMsgId.msg) {
			_maximizeSize = _singleUse = _forceReply = _persistent = false;
			_wasForMsgId = FullMsgId();
			_placeholder = QString();
			_impl = nullptr;
			return true;
		}
		return false;
	}

	const auto peerId = to->history()->peer->id;
	if (_wasForMsgId == FullMsgId(peerId, to->id) && !force) {
		return false;
	}

	_wasForMsgId = FullMsgId(peerId, to->id);

	auto markupFlags = to->replyKeyboardFlags();
	const auto markup = to->Get<HistoryMessageReplyMarkup>();
	const auto hasVisibleRows = markup
		&& !markup->data.rows.empty()
		&& !(markupFlags & ReplyMarkupFlag::Inline);
	_forceReply = markupFlags & ReplyMarkupFlag::ForceReply;
	_maximizeSize = !(markupFlags & ReplyMarkupFlag::Resize);
	_singleUse = (_forceReply && !hasVisibleRows)
		|| (markupFlags & ReplyMarkupFlag::SingleUse);
	_persistent = (markupFlags & ReplyMarkupFlag::Persistent);

	_placeholder = markup ? markup->data.placeholder : QString();

	_impl = nullptr;
	_accessibilityFocusedIndex = -1;
	if (hasVisibleRows) {
		_impl = std::make_unique<ReplyKeyboard>(
			to,
			std::make_unique<Style>(this, *_st));
		_accessibilityFocusedIndex = 0;
	}

	resizeToWidth(width(), _maxOuterHeight);

	return true;
}

bool BotKeyboard::hasMarkup() const {
	return _impl != nullptr;
}

bool BotKeyboard::forceReply() const {
	return _forceReply;
}

int BotKeyboard::resizeGetHeight(int newWidth) {
	updateStyle(newWidth);
	_height = st::botKbScroll.deltat + st::botKbScroll.deltab + (_impl ? _impl->naturalHeight() : 0);
	if (_maximizeSize) {
		accumulate_max(_height, _maxOuterHeight);
	}
	if (_impl) {
		int implWidth = newWidth - _st->margin - st::botKbScroll.width;
		int implHeight = _height - (st::botKbScroll.deltat + st::botKbScroll.deltab);
		_impl->resize(implWidth, implHeight);
	}
	return _height;
}

bool BotKeyboard::singleUse() const {
	return _singleUse;
}

bool BotKeyboard::persistent() const {
	return _persistent;
}

void BotKeyboard::updateStyle(int newWidth) {
	if (!_impl) return;

	int implWidth = newWidth - st::botKbButton.margin - st::botKbScroll.width;
	_st = _impl->isEnoughSpace(implWidth, st::botKbButton) ? &st::botKbButton : &st::botKbTinyButton;

	_impl->setStyle(std::make_unique<Style>(this, *_st));
}

void BotKeyboard::clearSelection() {
	if (_impl) {
		if (ClickHandler::clearActive(this)) {
			Ui::Tooltip::Hide();
			setCursor(style::cur_default);
		}
	}
}

std::vector<ReplyKeyboard::AccessibleButton> BotKeyboard::accessibleButtons() const {
	return _impl
		? _impl->collectAccessibleButtons()
		: std::vector<ReplyKeyboard::AccessibleButton>();
}

void BotKeyboard::setAccessibilityFocusedButton(int index) {
	const auto buttons = accessibleButtons();
	if (index < 0 || index >= int(buttons.size())) {
		return;
	}
	_accessibilityFocusedIndex = index;
	if (!hasFocus()) {
		setFocus();
	}
	accessibilityChildNameChanged(index);
	accessibilityChildFocused(index);
}

void BotKeyboard::activateAccessibleButton(int index) {
	const auto buttons = accessibleButtons();
	if (index < 0 || index >= int(buttons.size())) {
		return;
	}
	if (const auto link = buttons[index].link) {
		ActivateClickHandler(window(), link, {
			Qt::LeftButton,
			QVariant::fromValue(ClickHandlerContext{
				.itemId = _wasForMsgId,
				.sessionWindow = base::make_weak(_controller),
			}),
		});
	}
}

void BotKeyboard::focusInEvent(QFocusEvent *e) {
	RpWidget::focusInEvent(e);
	const auto count = accessibilityChildCount();
	if (count <= 0) {
		_accessibilityFocusedIndex = -1;
		return;
	}
	if (_accessibilityFocusedIndex < 0 || _accessibilityFocusedIndex >= count) {
		_accessibilityFocusedIndex = 0;
	}
	InvokeQueued(this, [=] {
		const auto currentCount = accessibilityChildCount();
		if (hasFocus()
			&& _accessibilityFocusedIndex >= 0
			&& _accessibilityFocusedIndex < currentCount) {
			accessibilityChildFocused(_accessibilityFocusedIndex);
		}
	});
}

void BotKeyboard::keyPressEvent(QKeyEvent *e) {
	const auto buttons = accessibleButtons();
	const auto count = int(buttons.size());
	if (count <= 0) {
		RpWidget::keyPressEvent(e);
		return;
	}
	const auto key = e->key();
	const auto modifiers = e->modifiers()
		& ~(Qt::KeypadModifier | Qt::GroupSwitchModifier);
	if (modifiers != Qt::NoModifier) {
		RpWidget::keyPressEvent(e);
		return;
	}
	if (_accessibilityFocusedIndex < 0 || _accessibilityFocusedIndex >= count) {
		_accessibilityFocusedIndex = 0;
	}
	if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
		activateAccessibleButton(_accessibilityFocusedIndex);
		e->accept();
		return;
	}
	auto nextIndex = -1;
	if (key == Qt::Key_Left) {
		nextIndex = (_accessibilityFocusedIndex > 0)
			? (_accessibilityFocusedIndex - 1)
			: (count - 1);
	} else if (key == Qt::Key_Right) {
		nextIndex = (_accessibilityFocusedIndex + 1 < count)
			? (_accessibilityFocusedIndex + 1)
			: 0;
	} else if (key == Qt::Key_Home) {
		nextIndex = 0;
	} else if (key == Qt::Key_End) {
		nextIndex = count - 1;
	} else if (key == Qt::Key_Up || key == Qt::Key_Down) {
		const auto dir = (key == Qt::Key_Up) ? -1 : 1;
		const auto &current = buttons[_accessibilityFocusedIndex];
		auto bestRowDist = 0;
		auto bestColDist = 0;
		for (auto i = 0; i != count; ++i) {
			const auto rowDelta = (buttons[i].row - current.row) * dir;
			if (rowDelta <= 0) {
				continue;
			}
			const auto colDist = std::abs(buttons[i].column - current.column);
			if (nextIndex < 0
				|| rowDelta < bestRowDist
				|| (rowDelta == bestRowDist && colDist < bestColDist)) {
				nextIndex = i;
				bestRowDist = rowDelta;
				bestColDist = colDist;
			}
		}
	}
	if (nextIndex >= 0 && nextIndex != _accessibilityFocusedIndex) {
		setAccessibilityFocusedButton(nextIndex);
		e->accept();
		return;
	}
	RpWidget::keyPressEvent(e);
}

QAccessible::Role BotKeyboard::accessibilityRole() const {
	return QAccessible::List;
}

Qt::FocusPolicy BotKeyboard::accessibilityFocusPolicy() {
	return Qt::TabFocus;
}

int BotKeyboard::accessibilityChildCount() const {
	return int(accessibleButtons().size());
}

QString BotKeyboard::accessibilityChildName(int index) const {
	const auto buttons = accessibleButtons();
	return (index >= 0 && index < int(buttons.size()))
		? buttons[index].text
		: QString();
}

QAccessible::State BotKeyboard::accessibilityChildState(int index) const {
	QAccessible::State state;
	const auto count = accessibilityChildCount();
	if (index >= 0 && index < count) {
		state.focusable = true;
		if (hasFocus() && index == _accessibilityFocusedIndex) {
			state.focused = true;
			state.active = true;
		}
	}
	return state;
}

QAccessible::Role BotKeyboard::accessibilityChildRole() const {
	return QAccessible::Button;
}

QRect BotKeyboard::accessibilityChildRect(int index) const {
	const auto buttons = accessibleButtons();
	if (index < 0 || index >= int(buttons.size())) {
		return QRect();
	}
	const auto x = rtl() ? st::botKbScroll.width : _st->margin;
	return buttons[index].rect.translated(x, st::botKbScroll.deltat);
}

bool BotKeyboard::accessibilityChildSupportsActions(int index) const {
	return index >= 0 && index < accessibilityChildCount();
}

quintptr BotKeyboard::accessibilityChildIdentity(int index) const {
	const auto count = accessibilityChildCount();
	return (index >= 0 && index < count) ? quintptr(index + 1) : 0;
}

int BotKeyboard::accessibilityChildIndexByIdentity(quintptr identity) const {
	const auto count = accessibilityChildCount();
	return (identity > 0 && identity <= quintptr(count))
		? int(identity - 1)
		: -1;
}

void BotKeyboard::accessibilityChildSetFocus(quintptr identity) {
	crl::on_main(this, [=] {
		const auto index = accessibilityChildIndexByIdentity(identity);
		if (index >= 0) {
			setAccessibilityFocusedButton(index);
		}
	});
}

void BotKeyboard::accessibilityChildActivate(quintptr identity) {
	crl::on_main(this, [=] {
		const auto index = accessibilityChildIndexByIdentity(identity);
		if (index >= 0) {
			setAccessibilityFocusedButton(index);
			activateAccessibleButton(index);
		}
	});
}

QPoint BotKeyboard::tooltipPos() const {
	return _lastMousePos;
}

bool BotKeyboard::tooltipWindowActive() const {
	return Ui::AppInFocus() && Ui::InFocusChain(window());
}

QString BotKeyboard::tooltipText() const {
	if (ClickHandlerPtr lnk = ClickHandler::getActive()) {
		return lnk->tooltip();
	}
	return QString();
}

void BotKeyboard::updateSelected() {
	Ui::Tooltip::Show(1000, this);

	if (!_impl) return;

	auto p = mapFromGlobal(_lastMousePos);
	auto x = rtl() ? st::botKbScroll.width : _st->margin;

	auto link = _impl->getLink(p - QPoint(x, _st->margin));
	if (ClickHandler::setActive(link, this)) {
		Ui::Tooltip::Hide();
		setCursor(link ? style::cur_pointer : style::cur_default);
	}
}

auto BotKeyboard::sendCommandRequests() const
-> rpl::producer<Bot::SendCommandRequest> {
	return _sendCommandRequests.events();
}

BotKeyboard::~BotKeyboard() = default;
