/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/history_inner_widget.h"

#include "api/api_attached_stickers.h"
#include "api/api_polls.h"
#include "api/api_stickers_creator.h"
#include "api/api_suggest_post.h"
#include "api/api_toggling_media.h"
#include "api/api_transcribes.h"
#include "api/api_views.h"
#include "api/api_who_reacted.h"
#include "apiwrap.h"
#include "base/platform/base_platform_info.h"
#include "base/qt/qt_common_adapters.h"
#include "base/qt/qt_key_modifiers.h"
#include "base/call_delayed.h"
#include "base/unixtime.h"
#include "boxes/about_sponsored_box.h"
#include "boxes/delete_messages_box.h"
#include "boxes/moderate_messages_box.h"
#include "boxes/pin_messages_box.h"
#include "boxes/report_messages_box.h"
#include "boxes/send_gif_with_caption_box.h"
#include "boxes/sticker_set_box.h"
#include "boxes/translate_box.h"
#include "chat_helpers/emoji_interactions.h"
#include "chat_helpers/message_field.h"
#include "chat_helpers/stickers_emoji_pack.h"
#include "core/application.h"
#include "core/click_handler_types.h"
#include "core/core_settings.h"
#include "core/file_utilities.h"
#include "core/phone_click_handler.h"
#include "history/history_item_components.h"
#include "history/view/history_view_reply.h"
#include "history/view/reactions/history_view_reactions_accessible_box.h"
#include "window/window_accessible_announcer.h"
#include "window/window_session_controller.h"
#include "data/components/factchecks.h"
#include "data/components/sponsored_messages.h"
#include "data/data_changes.h"
#include "data/data_channel.h"
#include "data/data_chat.h"
#include "data/data_chat_participant_status.h"
#include "data/data_document.h"
#include "data/data_file_click_handler.h"
#include "data/data_forum_topic.h"
#include "data/data_histories.h"
#include "data/data_message_reaction_id.h"
#include "data/data_messages.h"
#include "data/data_peer_values.h"
#include "data/data_photo.h"
#include "data/data_photo_media.h"
#include "data/data_poll.h"
#include "data/data_saved_music.h"
#include "data/data_saved_sublist.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "dialogs/ui/dialogs_video_userpic.h"
#include "history/view/controls/history_view_draft_options.h"
#include "history/view/controls/history_view_forward_panel.h"
#include "history/view/controls/history_view_suggest_options.h"
#include "history/view/media/history_view_gram_transfer.h"
#include "history/view/media/history_view_save_document_action.h"
#include "history/view/media/history_view_sticker.h"
#include "history/view/media/history_view_web_page.h"
#include "history/view/reactions/history_view_reactions.h"
#include "history/view/reactions/history_view_reactions_button.h"
#include "history/view/reactions/history_view_reactions_selector_keyboard.h"
#include "history/view/history_view_about_view.h"
#include "history/view/history_view_add_poll_option.h"
#include "history/view/history_view_context_menu.h"
#include "history/view/history_view_copy_selection.h"
#include "history/view/history_view_cursor_state.h"
#include "history/view/history_view_drag.h"
#include "history/view/history_view_element_overlay.h"
#include "history/view/history_view_emoji_interactions.h"
#include "history/view/history_view_message.h"
#include "history/view/history_view_quick_action.h"
#include "history/view/history_view_reaction_preview.h"
#include "history/view/history_view_read_metrics_tracker.h"
#include "history/view/history_view_reply_button.h"
#include "history/view/history_view_selection_modifier.h"
#include "history/view/history_view_service_message.h"
#include "history/view/history_view_top_peers_selector.h"
#include "history/view/history_view_touch_speed.h"
#include "history/view/history_view_translate_tracker.h"
#include "history/history_inner_widget_accessibility.h"
#include "history/history_item_components.h"
#include "history/history_item_helpers.h"
#include "history/history_item_text.h"
#include "history/history_widget.h"
#include "info/statistics/info_statistics_widget.h"
#include "info/info_memento.h"
#include "iv/editor/iv_editor_session.h"
#include "iv/iv_rich_message_html_export.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "main/main_session_settings.h"
#include "mainwidget.h"
#include "media/player/media_player_instance.h"
#include "menu/menu_item_download_files.h"
#include "menu/menu_item_rate_transcribe.h"
#include "menu/menu_item_rate_transcribe_session.h"
#include "menu/menu_sponsored.h"
#include "menu/menu_timecode_action.h"
#include "payments/payments_reaction_process.h"
#include "tgw/tgw_log_box.h"
#include "tgw/tgw_scroll.h"
#include "tgw/tgw_selection.h"
#include "tgw/tgw_touch.h"
#include "ui/accessible/ui_accessible_item.h"
#include "ui/boxes/edit_factcheck_box.h"
#include "ui/controls/delete_message_context_action.h"
#include "ui/controls/swipe_handler.h"
#include "ui/controls/who_reacted_context_action.h"
#include "ui/effects/message_sending_animation_controller.h"
#include "ui/effects/path_shift_gradient.h"
#include "ui/effects/reaction_fly_animation.h"
#include "ui/text/text_isolated_emoji.h"
#include "ui/text/text_utilities.h"
#include "ui/widgets/menu/menu_add_action_callback_factory.h"
#include "ui/widgets/menu/menu_multiline_action.h"
#include "ui/widgets/elastic_scroll.h"
#include "ui/widgets/popup_menu.h"
#include "ui/delayed_activation.h"
#include "ui/inactive_press.h"
#include "ui/power_saving.h"
#include "ui/rect.h"
#include "ui/screen_reader_mode.h"
#include "ui/ui_utility.h"
#include "window/notifications_manager.h"
#include "window/window_controller.h"
#include "window/window_peer_menu.h"
#include "window/window_session_controller.h"

#include "styles/style_chat.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QMimeData>
#include <QtGui/QClipboard>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>

namespace {

constexpr auto kScrollDateHideTimeout = 1000;
constexpr auto kScrollDateHideOnDayCrossingTimeout = crl::time(3000);
constexpr auto kUnloadHeavyPartsPages = 2;
constexpr auto kClearUserpicsAfter = 50;

// Helper binary search for an item in a list that is not completely
// above the given top of the visible area or below the given bottom of the visible area
// is applied once for blocks list in a history and once for items list in the found block.
template <bool TopToBottom, typename T>
int BinarySearchBlocksOrItems(const T &list, int edge) {
	// static_cast to work around GCC bug #78693
	auto start = 0, end = static_cast<int>(list.size());
	while (end - start > 1) {
		auto middle = (start + end) / 2;
		auto top = list[middle]->y();
		auto chooseLeft = (TopToBottom ? (top <= edge) : (top < edge));
		if (chooseLeft) {
			start = middle;
		} else {
			end = middle;
		}
	}
	return start;
}

} // namespace

// flick scroll taken from http://qt-project.org/doc/qt-4.8/demos-embedded-anomaly-src-flickcharm-cpp.html

HistoryMainElementDelegateMixin::HistoryMainElementDelegateMixin() = default;

HistoryMainElementDelegateMixin::~HistoryMainElementDelegateMixin()
	= default;

class HistoryMainElementDelegate final
	: public HistoryView::ElementDelegate
	, public HistoryMainElementDelegateMixin {
public:
	using Element = HistoryView::Element;

	HistoryView::Context elementContext() override {
		return HistoryView::Context::History;
	}
	bool elementUnderCursor(
			not_null<const Element*> view) override {
		return (Element::Moused() == view);
	}
	HistoryView::SelectionModeResult elementInSelectionMode(
			const Element *view) override {
		if (view && view->data()->isSponsored()) {
			return HistoryView::SelectionModeResult();
		}
		return _widget
			? _widget->inSelectionMode(view)
			: HistoryView::SelectionModeResult();
	}
	bool elementIntersectsRange(
			not_null<const Element*> view,
			int from,
			int till) override {
		return _widget
			? _widget->elementIntersectsRange(view, from, till)
			: false;
	}
	void elementStartStickerLoop(
			not_null<const Element*> view) override {
		if (_widget) {
			_widget->elementStartStickerLoop(view);
		}
	}
	void elementShowPollResults(
			not_null<PollData*> poll,
			FullMsgId context) override {
		if (_widget) {
			_widget->elementShowPollResults(poll, context);
		}
	}
	void elementShowAddPollOption(
			not_null<Element*> view,
			not_null<PollData*> poll,
			FullMsgId context,
			QRect optionRect) override {
		if (_widget) {
			_widget->elementShowAddPollOption(view, poll, context, optionRect);
		}
	}
	void elementSubmitAddPollOption(FullMsgId context) override {
		if (_widget) {
			_widget->elementSubmitAddPollOption(context);
		}
	}
	void elementOpenPhoto(
			not_null<PhotoData*> photo,
			FullMsgId context) override {
		if (_widget) {
			_widget->elementOpenPhoto(photo, context);
		}
	}
	void elementOpenDocument(
			not_null<DocumentData*> document,
			FullMsgId context,
			bool showInMediaView = false) override {
		if (_widget) {
			_widget->elementOpenDocument(
				document,
				context,
				showInMediaView);
		}
	}
	bool elementScrollToLocalY(
			not_null<const Element*> view,
			int localTop) override {
		return _widget
			? _widget->scrollToElementLocalY(view, localTop)
			: false;
	}
	void elementCancelUpload(const FullMsgId &context) override {
		if (_widget) {
			_widget->elementCancelUpload(context);
		}
	}
	void elementTransferProgressChanged(
			not_null<const Element*> view,
			int percent) override {
		if (_widget) {
			_widget->elementTransferProgressChanged(view, percent);
		}
	}
	void elementShowTooltip(
			const TextWithEntities &text,
			Fn<void()> hiddenCallback) override {
		if (_widget) {
			_widget->elementShowTooltip(text, hiddenCallback);
		}
	}
	void elementShowHiddenSenderTooltip(
			FullMsgId itemId,
			const TextWithEntities &text) override {
		if (_widget) {
			_widget->elementShowHiddenSenderTooltip(itemId, text);
		}
	}
	bool elementAnimationsPaused() override {
		return _widget ? _widget->elementAnimationsPaused() : false;
	}
	bool elementHideReply(not_null<const Element*> view) override {
		if (!view->isTopicRootReply()) {
			return false;
		}
		const auto reply = view->data()->Get<HistoryMessageReply>();
		return reply && !reply->fields().manualQuote;
	}
	bool elementShownUnread(not_null<const Element*> view) override {
		return view->data()->unread(view->data()->history());
	}
	void elementSendBotCommand(
			const QString &command,
			const FullMsgId &context) override {
		if (_widget) {
			_widget->elementSendBotCommand(command, context);
		}
	}
	void elementSearchInList(
			const QString &query,
			const FullMsgId &context) override {
		if (_widget) {
			_widget->elementSearchInList(query, context);
		}
	}
	void elementHandleViaClick(not_null<UserData*> bot) override {
		if (_widget) {
			_widget->elementHandleViaClick(bot);
		}
	}
	HistoryView::ElementChatMode elementChatMode() override {
		using Mode = HistoryView::ElementChatMode;
		return _widget ? _widget->elementChatMode() : Mode::Default;
	}
	not_null<Ui::PathShiftGradient*> elementPathShiftGradient() override {
		Expects(_widget != nullptr);

		return _widget->elementPathShiftGradient();
	}
	void elementReplyTo(const FullReplyTo &to) override {
		if (_widget) {
			_widget->elementReplyTo(to);
		}
	}
	void elementStartInteraction(not_null<const Element*> view) override {
		if (_widget) {
			_widget->elementStartInteraction(view);
		}
	}
	void elementStartPremium(
			not_null<const Element*> view,
			Element *replacing) override {
		if (_widget) {
			_widget->elementStartPremium(view, replacing);
		}
	}
	void elementCancelPremium(not_null<const Element*> view) override {
		if (_widget) {
			_widget->elementCancelPremium(view);
		}
	}
	void elementStartEffect(
			not_null<const Element*> view,
			Element *replacing) override {
		if (_widget) {
			_widget->elementStartEffect(view, replacing);
		}
	}

	QString elementAuthorRank(not_null<const Element*> view) override {
		return {};
	}

	bool elementHideTopicButton(not_null<const Element*> view) override {
		return false;
	}

	HistoryView::GramReadLine *elementGramReadLine() override {
		return _widget ? _widget->elementGramReadLine() : nullptr;
	}

	not_null<HistoryView::ElementDelegate*> delegate() override {
		return this;
	}

};

HistoryInner::HistoryInner(
	not_null<HistoryWidget*> historyWidget,
	not_null<Ui::ElasticScroll*> scroll,
	not_null<Window::SessionController*> controller,
	not_null<History*> history)
: RpWidget(scroll)
, _widget(historyWidget)
, _scroll(scroll)
, _controller(controller)
, _peer(history->peer)
, _history(history)
, _elementDelegate(_history->delegateMixin()->delegate())
, _emojiInteractions(std::make_unique<HistoryView::EmojiInteractions>(
	this,
	controller->content(),
	&controller->session(),
	[=](not_null<const Element*> view) { return itemTop(view); }))
, _migrated(history->migrateFrom())
, _translateTracker(std::make_unique<HistoryView::TranslateTracker>(history))
, _readMetricsTracker(std::make_unique<HistoryView::ReadMetricsTracker>(
	&_peer->session(),
	[surface = HistoryView::ChatReadSurface(_peer)](not_null<HistoryItem*>) {
		return Api::ReadMetricTag{ .surface = surface };
	}))
, _pathGradient(
	HistoryView::MakePathShiftGradient(
		controller->chatStyle(),
		[=] { update(); }))
, _reactionsManager(
	std::make_unique<HistoryView::Reactions::Manager>(
		this,
		[=](QRect updated) { update(updated); }))
, _replyButtonManager(
	std::make_unique<HistoryView::ReplyButton::Manager>(
		[=](QRect updated) { update(updated); }))
, _touchSelectTimer([=] { onTouchSelect(); })
, _widgetTouch(Tgw::ListTouch::Create(this))
, _widgetSelection(Tgw::ListSelection::Create(this))
, _touchScrollTimer([=] { onTouchScrollTimer(); })
, _touchElastic(scroll, [=](QPoint d, bool) { return _widget->touchScroll(d); })
, _middleClickAutoscroll(
	[=](int d) { _scroll->scrollToY(_scroll->scrollTop() + d); },
	[=](const QCursor &cursor) { setCursor(cursor); },
	[=] { mouseActionUpdate(QCursor::pos()); setCursor(_cursor); },
	[=] { return window()->isActiveWindow(); })
, _scrollDateCheck([this] { scrollDateCheck(); })
, _scrollDateHideTimer([this] { scrollDateHideByTimer(); }) {
	hide();
	_history->delegateMixin()->setCurrent(this);
	if (_migrated) {
		_migrated->delegateMixin()->setCurrent(this);
		_migrated->translateTo(_history->translatedTo());
	}

	Window::ChatThemeValueFromPeer(
		controller,
		_peer
	) | rpl::on_next([=](std::shared_ptr<Ui::ChatTheme> &&theme) {
		_theme = std::move(theme);
		controller->setChatStyleTheme(_theme);
	}, lifetime());
	Assert(_theme != nullptr);

	setAttribute(Qt::WA_AcceptTouchEvents);

	refreshAboutView();

	setMouseTracking(true);
	setAccessibleName(tr::lng_sr_message_list(tr::now));
	rpl::merge(
		Core::App().settings().groupedMediaIndividualValue() | rpl::to_empty,
		Core::App().settings().inlineTranscribeButtonValue() | rpl::to_empty,
		Core::App().settings().hideMediaMetadataValue() | rpl::to_empty
	) | rpl::on_next([=] {
		invalidateAccessibleElements();
		update();
	}, lifetime());

	session().downloaderTaskFinished(
	) | rpl::on_next([=] {
		if (!Ui::ScreenReaderModeActive()) {
			return;
		}
		_activeInteractiveView = nullptr;
		_activeInteractiveItem = nullptr;
		const auto &rows = accessibleRows();
		using Kind = HistoryView::AccessibleHistoryRow::Kind;
		for (auto row = 0, n = int(rows.size()); row != n; ++row) {
			if (rows[row].kind != Kind::Message
				&& rows[row].kind != Kind::GroupPart) {
				continue;
			}
			const auto media = rows[row].item->media();
			if (!media || (!media->document() && !media->photo())) {
				continue;
			}
			const auto top = itemTop(rows[row].view);
			const auto visible = (top >= 0)
				&& (top + rows[row].view->height() > _visibleAreaTop)
				&& (top < _visibleAreaBottom);
			if (visible || row == _accessibilityFocusedIndex) {
				accessibilityChildNameChanged(row);
			}
		}
	}, lifetime());

	session().api().transcribes().updates(
	) | rpl::on_next([=](FullMsgId itemId) {
		if (!Ui::ScreenReaderModeActive()) {
			return;
		}
		_activeInteractiveView = nullptr;
		_activeInteractiveItem = nullptr;
		const auto &rows = accessibleRows();
		using Kind = HistoryView::AccessibleHistoryRow::Kind;
		for (auto row = 0, n = int(rows.size()); row != n; ++row) {
			if ((rows[row].kind == Kind::Message
					|| rows[row].kind == Kind::GroupPart)
				&& rows[row].item->fullId() == itemId) {
				accessibilityChildNameChanged(row);
				const auto &subItems = computeInteractiveSubItems(row);
				const auto cols = int(computeActiveColumns(row).size());
				for (auto s = 0; s != int(subItems.size()); ++s) {
					if (subItems[s].kind
						== HistoryView::InteractiveSubItem::Kind::Transcribe) {
						if (const auto iface
							= QAccessible::queryAccessibleInterface(this)) {
							if (const auto rowIface = iface->child(row)) {
								if (const auto subIface
									= rowIface->child(cols + s)) {
									QAccessibleEvent ev(
										subIface,
										QAccessible::NameChanged);
									QAccessible::updateAccessibility(&ev);
								}
							}
						}
					}
				}
			}
		}
	}, lifetime());
	Core::App().inAppKeyPressed(
	) | rpl::on_next([=] {
		registerReadMetricsActivity();
	}, lifetime());
	_readMetricsTracker->registerActivity(); // Opening counts.
	_controller->gifPauseLevelChanged(
	) | rpl::on_next([=] {
		if (!elementAnimationsPaused()) {
			update();
		}
	}, lifetime());

	using PlayRequest = ChatHelpers::EmojiInteractionPlayRequest;
	_controller->emojiInteractions().playRequests(
	) | rpl::filter([=](const PlayRequest &request) {
		return (request.item->history() == _history)
			&& _controller->widget()->isActive();
	}) | rpl::on_next([=](PlayRequest &&request) {
		if (const auto view = viewByItem(request.item)) {
			_emojiInteractions->play(std::move(request), view);
		}
	}, lifetime());
	_emojiInteractions->playStarted(
	) | rpl::on_next([=](QString &&emoji) {
		_controller->emojiInteractions().playStarted(_peer, std::move(emoji));
	}, lifetime());

	_reactionsManager->chosen(
	) | rpl::on_next([=](ChosenReaction reaction) {
		_reactionsManager->updateButton({});
		reactionChosen(reaction);
	}, lifetime());

	session().data().peerDecorationsUpdated(
	) | rpl::on_next([=] {
		update();
	}, lifetime());
	session().data().itemRemoved(
	) | rpl::on_next(
		[this](auto item) { itemRemoved(item); },
		lifetime());
	session().data().newItemAdded(
	) | rpl::filter([=](not_null<HistoryItem*> item) {
		const auto history = item->history();
		return (history == _history)
			|| (_migrated && history == _migrated);
	}) | rpl::on_next([=] {
		checkAnnounceFirstMessages();
	}, lifetime());
	setupThanosEffect();
	session().data().viewRemoved(
	) | rpl::on_next(
		[this](auto view) { viewRemoved(view); },
		lifetime());
	rpl::merge(
		session().data().historyUnloaded(),
		session().data().historyCleared()
	) | rpl::filter([this](not_null<const History*> history) {
		return (_history == history);
	}) | rpl::on_next([this] {
		mouseActionCancel();
	}, lifetime());
	session().data().viewRepaintRequest(
	) | rpl::on_next([this](Data::RequestViewRepaint data) {
		repaintItem(data.view, data.rect);
	}, lifetime());
	session().data().viewLayoutChanged(
	) | rpl::filter([=](not_null<const Element*> view) {
		return (view == viewByItem(view->data()));
	}) | rpl::on_next([=](not_null<const Element*> view) {
		markReadMetricsStale();
		if (view->isUnderCursor()) {
			mouseActionUpdate();
		}
	}, lifetime());

	session().data().itemDataChanges(
	) | rpl::on_next([=](not_null<HistoryItem*> item) {
		if (const auto view = viewByItem(item)) {
			view->itemDataChanged();
		}
	}, lifetime());

	session().changes().historyUpdates(
		_history,
		(Data::HistoryUpdate::Flag::OutboxRead
			| Data::HistoryUpdate::Flag::TranslatedTo)
	) | rpl::on_next([=] {
		update();
	}, lifetime());

	HistoryView::Reactions::SetupManagerList(
		_reactionsManager.get(),
		_reactionsItem.value());

	Core::App().settings().cornerReactionValue(
	) | rpl::on_next([=](bool value) {
		_useCornerReaction = value;
		if (!value) {
			_reactionsManager->updateButton({});
		}
	}, lifetime());

	Core::App().settings().cornerReplyValue(
	) | rpl::on_next([=](bool value) {
		_useCornerReply = value;
		if (!value) {
			_replyButtonManager->updateButton({});
		}
	}, lifetime());

	controller->adaptive().chatWideValue(
	) | rpl::on_next([=](bool wide) {
		_isChatWide = wide;
		if (_overlayHost) {
			_overlayHost->hide();
		}
	}, lifetime());

	_selectScroll.scrolls(
	) | rpl::on_next([=](int d) {
		_scroll->scrollToY(_scroll->scrollTop() + d);
	}, _scroll->lifetime());

	setupSharingDisallowed();
	setupSwipeReplyAndBack();
}

void HistoryInner::reactionChosen(const ChosenReaction &reaction) {
	const auto item = session().data().message(reaction.context);
	if (!item) {
		return;
	} else if (reaction.id.paid()) {
		Payments::ShowPaidReactionDetails(
			_controller,
			item,
			viewByItem(item),
			HistoryReactionSource::Selector);
		return;
	} else if (Window::ShowReactPremiumError(
			_controller,
			item,
			reaction.id)) {
		if (_menu) {
			_menu->hideMenu();
		}
		return;
	}
	item->toggleReaction(reaction.id, HistoryReactionSource::Selector);
	if (!ranges::contains(item->chosenReactions(), reaction.id)) {
		return;
	} else if (const auto view = viewByItem(item)) {
		if (const auto top = itemTop(view); top >= 0) {
			const auto geometry = reaction.localGeometry.isEmpty()
				? mapFromGlobal(reaction.globalGeometry)
				: reaction.localGeometry;
			view->animateReaction({
				.id = reaction.id,
				.flyIcon = reaction.icon,
				.flyFrom = geometry.translated(0, -top),
			});
		}
	}
}

Main::Session &HistoryInner::session() const {
	return _controller->session();
}

void HistoryInner::setupSharingDisallowed() {
	Expects(_peer != nullptr);

	_sharingDisallowed = Data::AllowsForwardingValue(
		_peer
	) | rpl::map(!rpl::mappers::_1);

	const auto clearIfRestricted = [=] {
		if (hasSelectRestriction() && !getSelectedItems().empty()) {
			_widget->clearSelected();
			if (_mouseAction == MouseAction::PrepareSelect) {
				mouseActionCancel();
			}
		}
	};

	if (const auto chat = _peer->asChat()) {
		auto rights = chat->adminRightsValue();
		auto canDelete = std::move(
			rights
		) | rpl::map([=] {
			return chat->canDeleteMessages();
		});
		rpl::combine(
			_sharingDisallowed.value(),
			std::move(canDelete)
		) | rpl::on_next([=] {
			clearIfRestricted();
		}, lifetime());
	} else if (const auto channel = _peer->asChannel()) {
		auto rights = channel->adminRightsValue();
		auto canDelete = std::move(
			rights
		) | rpl::map([=] {
			return channel->canDeleteMessages();
		});
		rpl::combine(
			_sharingDisallowed.value(),
			std::move(canDelete)
		) | rpl::on_next([=] {
			clearIfRestricted();
		}, lifetime());
	} else {
		_sharingDisallowed.value(
		) | rpl::on_next([=] {
			clearIfRestricted();
		}, lifetime());
	}
}

void HistoryInner::setupSwipeReplyAndBack() {
	if (!_peer) {
		return;
	}

	auto update = [=, history = _history](
			Ui::Controls::SwipeContextData data) {
		if (data.translation > 0) {
			if (!_swipeBackData.callback) {
				_swipeBackData = Ui::Controls::SetupSwipeBack(
					_widget,
					[=]() -> std::pair<QColor, QColor> {
						auto context = preparePaintContext({});
						return {
							context.st->msgServiceBg()->c,
							context.st->msgServiceFg()->c,
						};
					});
			}
			_swipeBackData.callback(data);
			return;
		} else if (_swipeBackData.lifetime) {
			_swipeBackData = {};
		}
		const auto changed = (_gestureHorizontal.msgBareId != data.msgBareId)
			|| (_gestureHorizontal.translation != data.translation)
			|| (_gestureHorizontal.reachRatio != data.reachRatio);
		if (changed) {
			_gestureHorizontal = data;
			const auto item = history->peer->owner().message(
				history->peer->id,
				MsgId{ data.msgBareId });
			if (item) {
				repaintItem(item);
			}
		}
	};

	const auto canConsumeHorizontalScroll = [=](QPoint position, int delta) {
		auto result = false;
		enumerateItems<EnumItemsDirection::BottomToTop>([&](
				not_null<Element*> view,
				int itemtop,
				int itembottom) {
			if ((position.y() < itemtop)
				|| (position.y() > itembottom)
				|| (!view->data()->isRegular()
					&& (!view->data()->isEphemeral()
						|| view->data()->out()))
				|| view->data()->isService()) {
				return true;
			}
			result = view->canConsumeHorizontalScroll(
				mapPointToItem(position, view),
				delta);
			return false;
		});
		return result;
	};

	auto init = [=, show = _controller->uiShow()](
			Ui::Controls::SwipeHandlerInitData data) {
		auto result = Ui::Controls::SwipeHandlerFinishData();
		const auto horizontalScrollDelta = (data.direction == Qt::LeftToRight)
			? 1
			: -1;
		if (canConsumeHorizontalScroll(
				data.cursorPosition,
				horizontalScrollDelta)) {
			return result;
		}
		if (data.direction == Qt::RightToLeft) {
			auto good = true;
			enumerateItems<EnumItemsDirection::BottomToTop>([&](
					not_null<Element*> view,
					int itemtop,
					int itembottom) {
				if (view->data()->showSimilarChannels()) {
					good = false;
					return true;
				}
				return false;
			});
			if (good) {
				return Ui::Controls::DefaultSwipeBackHandlerFinishData([=] {
					_controller->showBackFromStack();
				});
			} else {
				return Ui::Controls::SwipeHandlerFinishData();
			}
		}
		if (inSelectionMode().inSelectionMode) {
			return result;
		}
		enumerateItems<EnumItemsDirection::BottomToTop>([&](
				not_null<Element*> view,
				int itemtop,
				int itembottom) {
			if ((data.cursorPosition.y() < itemtop)
				|| (data.cursorPosition.y() > itembottom)
				|| (!view->data()->isRegular()
					&& (!view->data()->isEphemeral()
						|| view->data()->out()))
				|| view->data()->showSimilarChannels()
				|| (view->data()->isService()
					&& !HistoryView::ServiceAllowsSwipeReply(
						view->data()))) {
				return true;
			}
			const auto item = lookupItemByPoint(
				data.cursorPosition,
				view);
			const auto canSendReply = CanSendReply(item);
			const auto canReply = (canSendReply || item->allowsForward());
			if (!canReply) {
				return true;
			}
			if (_overlayHost) {
				_overlayHost->hide();
			}
			const auto viewItemId = view->data()->fullId();
			const auto itemId = item->fullId();
			result.msgBareId = viewItemId.msg.bare;
			result.callback = [=] {
				const auto still = show->session().data().message(viewItemId);
				const auto selected = still
					? selectedQuote(still)
					: HistoryView::SelectedQuote();
				const auto exact = selected.item
					? selected.item
					: show->session().data().message(itemId);
				if (!exact) {
					return;
				}
				Window::ActivateWindow(_controller);
				_widget->replyToMessage({
					.messageId = exact->fullId(),
					.quote = selected.highlight.quote,
					.quoteOffset = selected.highlight.quoteOffset,
					.richQuote = selected.highlight.richQuote,
				});
				if (selected) {
					_widget->clearSelected();
				}
			};
			return false;
		});
		return result;
	};

	Ui::Controls::SetupSwipeHandler({
		.widget = this,
		.scroll = _scroll,
		.update = std::move(update),
		.init = std::move(init),
		.dontStart = rpl::combine(
			_touchMaybeSelecting.value(),
			_scroll->positionValue()
		) | rpl::map([](bool selecting, Ui::ElasticScrollPosition position) {
			return selecting || (position.overscroll > 0);
		}),
		.handoff = _widgetTouch->swipeHandoff(),
		.skipWheelEvent = [=](not_null<QWheelEvent*> event) {
			const auto delta = Ui::ScrollDelta(event);
			if (std::abs(delta.x()) <= std::abs(delta.y())) {
				return false;
			}
			return canConsumeHorizontalScroll(
				mapFromGlobal(event->globalPosition().toPoint()),
				delta.x());
		},
	});
}

bool HistoryInner::hasSelectRestriction() const {
	if (_chooseForReportReason.has_value()) {
		return false;
	} else if (session().frozen()) {
		return true;
	} else if (!_sharingDisallowed.current()) {
		return false;
	} else if (const auto chat = _peer->asChat()) {
		return !chat->canDeleteMessages();
	} else if (const auto channel = _peer->asChannel()) {
		return !channel->canDeleteMessages();
	}
	return true;
}

void HistoryInner::messagesReceived(
		not_null<PeerData*> peer,
		const QVector<MTPMessage> &messages) {
	if (_thanosController && !messages.isEmpty()) {
		_thanosController->notePrependBaseline(historyHeight());
	}
	const auto anchor = _history->scrollTopItem
		? _history->scrollTopItem
		: (_migrated ? _migrated->scrollTopItem : nullptr);
	if (anchor && !messages.isEmpty() && !_prependAnchorId) {
		_prependAnchorId = anchor->data()->fullId();
		_prependAnchorDateHeight = anchor->displayedDateHeight();
	}
	if (_history->peer == peer) {
		_history->addOlderSlice(messages);
		if (!messages.isEmpty()) {
			_translateTracker->addBunchFromBlocks();
		}
	} else if (_migrated && _migrated->peer == peer) {
		const auto newLoaded = _migrated
			&& _migrated->isEmpty()
			&& !_history->isEmpty();
		_migrated->addOlderSlice(messages);
		if (newLoaded) {
			_migrated->addNewerSlice(QVector<MTPMessage>());
		}
	}
	checkAnnounceFirstMessages();
}

void HistoryInner::messagesReceivedDown(
		not_null<PeerData*> peer,
		const QVector<MTPMessage> &messages) {
	if (_history->peer == peer) {
		const auto oldLoaded = _migrated
			&& _history->isEmpty()
			&& !_migrated->isEmpty();
		_history->addNewerSlice(messages);
		if (oldLoaded) {
			_history->addOlderSlice(QVector<MTPMessage>());
		}
	} else if (_migrated && _migrated->peer == peer) {
		_migrated->addNewerSlice(messages);
	}
}

void HistoryInner::repaintItem(const HistoryItem *item) {
	if (const auto view = viewByItem(item)) {
		repaintItem(view);
	}
}

void HistoryInner::repaintItem(const Element *view) {
	if (_widget->skipItemRepaint()) {
		return;
	}
	const auto top = itemTop(view);
	if (top >= 0) {
		const auto range = view->verticalRepaintRange();
		update(0, top + range.top, width(), range.height);
		const auto id = view->data()->fullId();
		if (const auto area = _reactionsManager->lookupEffectArea(id)) {
			update(*area);
		}
	}
}

void HistoryInner::repaintItem(const Element *view, QRect rect) {
	if (rect.isNull()) {
		return repaintItem(view);
	}
	if (_widget->skipItemRepaint()) {
		return;
	}
	const auto top = itemTop(view);
	if (top >= 0) {
		update(rect.translated(0, top));
	}
}

template <bool TopToBottom, typename Method>
void HistoryInner::enumerateItemsInHistory(History *history, int historytop, Method method) {
	// No displayed messages in this history.
	if (historytop < 0 || history->isEmpty()) {
		return;
	}
	if (_visibleAreaBottom <= historytop || historytop + history->height() <= _visibleAreaTop) {
		return;
	}

	auto collapseGapsTotal = 0;
	for (const auto &gap : collapseGaps()) {
		collapseGapsTotal += gap.height;
	}

	auto searchEdge = TopToBottom
		? (_visibleAreaTop - collapseGapsTotal)
		: _visibleAreaBottom;

	// Binary search for blockIndex of the first block that is not completely below the visible area.
	auto blockIndex = BinarySearchBlocksOrItems<TopToBottom>(history->blocks, searchEdge - historytop);

	// Binary search for itemIndex of the first item that is not completely below the visible area.
	auto block = history->blocks[blockIndex].get();
	auto blocktop = historytop + block->y();
	auto blockbottom = blocktop + block->height();
	auto itemIndex = BinarySearchBlocksOrItems<TopToBottom>(block->messages, searchEdge - blocktop);

	const auto gapCount = int(collapseGaps().size());
	auto nextGapIndex = TopToBottom ? 0 : gapCount;
	auto collapseShift = TopToBottom ? 0 : collapseGapsTotal;

	while (true) {
		while (true) {
			auto view = block->messages[itemIndex].get();
			auto logicalTop = blocktop + view->y();

			if (TopToBottom) {
				while (nextGapIndex < gapCount) {
					const auto &gap = collapseGaps()[nextGapIndex];
					if (logicalTop < gap.absY) break;
					collapseShift += gap.height;
					++nextGapIndex;
				}
			} else {
				while (nextGapIndex > 0) {
					const auto &gap = collapseGaps()[nextGapIndex - 1];
					if (logicalTop >= gap.absY) break;
					collapseShift -= gap.height;
					--nextGapIndex;
				}
			}

			auto itemtop = logicalTop + collapseShift;
			auto itembottom = itemtop + view->height();

			if (TopToBottom) {
				if (itembottom <= _visibleAreaTop) {
					if (++itemIndex >= block->messages.size()) {
						break;
					}
					continue;
				}
			} else {
				if (itemtop >= _visibleAreaBottom) {
					if (--itemIndex < 0) {
						break;
					}
					continue;
				}
			}

			if (!method(view, itemtop, itembottom)) {
				return;
			}

			// Skip all the items that are below / above the visible area.
			if (TopToBottom) {
				if (itembottom >= _visibleAreaBottom) {
					return;
				}
			} else {
				if (itemtop <= _visibleAreaTop) {
					return;
				}
			}

			if (TopToBottom) {
				if (++itemIndex >= block->messages.size()) {
					break;
				}
			} else {
				if (--itemIndex < 0) {
					break;
				}
			}
		}

		// Skip all the rest blocks that are below / above the visible area.
		if (TopToBottom) {
			if (blockbottom >= _visibleAreaBottom) {
				return;
			}
		} else {
			if (blocktop <= _visibleAreaTop) {
				return;
			}
		}

		if (TopToBottom) {
			if (++blockIndex >= history->blocks.size()) {
				return;
			}
		} else {
			if (--blockIndex < 0) {
				return;
			}
		}
		block = history->blocks[blockIndex].get();
		blocktop = historytop + block->y();
		blockbottom = blocktop + block->height();
		if (TopToBottom) {
			itemIndex = 0;
		} else {
			itemIndex = block->messages.size() - 1;
		}
	}
}

bool HistoryInner::canHaveFromUserpics() const {
	if (_peer->isUser()
		&& !_peer->isSelf()
		&& !_peer->isRepliesChat()
		&& !_peer->isVerifyCodes()
		&& !_isChatWide
		&& !_history->hasGuestChatBotMessages()) {
		return false;
	} else if (const auto channel = _peer->asBroadcast()) {
		return channel->signatureProfiles();
	}
	return _isChatWide || !_removeFromUserpics;
}

void HistoryInner::toggleRemoveFromUserpics(bool remove) {
	_removeFromUserpics = remove;
}

template <typename Method>
void HistoryInner::enumerateUserpics(Method method) {
	if (!canHaveFromUserpics()) {
		return;
	}

	// Find and remember the top of an attached messages pack
	// -1 means we didn't find an attached to next message yet.
	int lowestAttachedItemTop = -1;

	auto userpicCallback = [&](not_null<Element*> view, int itemtop, int itembottom) {
		// Skip all service messages.
		const auto item = view->data();
		if (view->isHidden() || item->isService()) {
			return true;
		}

		if (lowestAttachedItemTop < 0 && view->isAttachedToNext()) {
			lowestAttachedItemTop = itemtop + view->marginTop();
		}

		// Call method on a userpic for all messages that have it and for those who are not showing it
		// because of their attachment to the next message if they are bottom-most visible.
		if (view->displayFromPhoto()
			|| (view->hasFromPhoto()
				&& view->isAttachedToNext()
				&& itembottom >= _visibleAreaBottom)) {
			if (lowestAttachedItemTop < 0) {
				lowestAttachedItemTop = itemtop + view->marginTop();
			}
			// Attach userpic to the bottom of the visible area with the same margin as the last message.
			auto userpicMinBottomSkip = _historyMarginBottom + st::msgMargin.bottom();
			auto userpicBottom = std::min(
				itembottom - view->marginBottom(),
				_visibleAreaBottom - userpicMinBottomSkip);

			// Do not let the userpic go above the attached messages pack top line.
			userpicBottom = std::max(
				userpicBottom,
				lowestAttachedItemTop + st::msgPhotoSize);

			// Call the template callback function that was passed
			// and return if it finished everything it needed.
			if (!method(view, userpicBottom - st::msgPhotoSize)) {
				return false;
			}
		}

		// Forget the found top of the pack, search for the next one from scratch.
		if (!view->isAttachedToNext()) {
			lowestAttachedItemTop = -1;
		}

		return true;
	};

	enumerateItems<EnumItemsDirection::TopToBottom>(userpicCallback);
}

template <typename Method>
void HistoryInner::enumerateDates(Method method) {
	auto drawtop = historyDrawTop();

	// Find and remember the bottom of an single-day messages pack
	// -1 means we didn't find a same-day with previous message yet.
	auto lowestInOneDayItemBottom = -1;

	auto dateCallback = [&](not_null<Element*> view, int itemtop, int itembottom) {
		const auto item = view->data();
		if (lowestInOneDayItemBottom < 0 && view->isInOneDayWithPrevious()) {
			lowestInOneDayItemBottom = itembottom - view->marginBottom();
		}

		// Call method on a date for all messages that have it and for those who are not showing it
		// because they are in a one day together with the previous message if they are top-most visible.
		if (view->displayDate() || (!item->isEmpty() && itemtop <= _visibleAreaTop)) {
			// skip the date of history migrate item if it will be in migrated
			if (itemtop < drawtop && item->history() == _history) {
				if (itemtop > _visibleAreaTop) {
					// Previous item (from the _migrated history) is drawing date now.
					return false;
				}
			}

			if (lowestInOneDayItemBottom < 0) {
				lowestInOneDayItemBottom = itembottom - view->marginBottom();
			}
			const auto collapsed = Ui::CollapseDateShift(
				collapseGaps(),
				itemtop);

			// Attach date to the top of the visible area with the same margin as it has in service message.
			int dateTop = std::max(itemtop - collapsed, _visibleAreaTop)
				+ st::msgServiceMargin.top();

			// Do not let the date go below the single-day messages pack bottom line.
			int dateHeight = st::msgServicePadding.bottom() + st::msgServiceFont->height + st::msgServicePadding.top();
			dateTop = std::min(
				dateTop,
				lowestInOneDayItemBottom - dateHeight);

			// Call the template callback function that was passed
			// and return if it finished everything it needed.
			if (!method(view, itemtop, dateTop)) {
				return false;
			}
		}

		// Forget the found bottom of the pack, search for the next one from scratch.
		if (!view->isInOneDayWithPrevious()) {
			lowestInOneDayItemBottom = -1;
		}

		return true;
	};

	enumerateItems<EnumItemsDirection::BottomToTop>(dateCallback);
}

template <typename Method>
void HistoryInner::enumerateForumThreadBars(Method method) {
	if (!_history->hasForumThreadBars()) {
		return;
	}

	const auto skip = (_scrollDateOpacity.animating() || _scrollDateShown)
		? int(base::SafeRound(
			(_scrollDateOpacity.value(_scrollDateShown ? 1. : 0.)
				* (st::msgServicePadding.bottom()
					+ st::msgServiceFont->height
					+ st::msgServicePadding.top()
					+ st::msgServiceMargin.top()))))
		: 0;

	// Find and remember the bottom of an single-day messages pack
	// -1 means we didn't find a same-day with previous message yet.
	auto lowestInOneBunchItemBottom = -1;

	auto barCallback = [&](not_null<Element*> view, int itemtop, int itembottom) {
		const auto item = view->data();
		if (lowestInOneBunchItemBottom < 0 && view->isInOneBunchWithPrevious()) {
			lowestInOneBunchItemBottom = itembottom - view->marginBottom();
		}

		// Call method on a bar for all messages that have it and for those who are not showing it
		// because they are in a one day together with the previous message if they are top-most visible.
		if (view->displayForumThreadBar() || (!item->isEmpty() && itemtop <= _visibleAreaTop)) {
			if (lowestInOneBunchItemBottom < 0) {
				lowestInOneBunchItemBottom = itembottom - view->marginBottom();
			}
			// Attach bar to the top of the visible area with the same margin as it has in service message.
			int barTop = std::max(
				itemtop + view->displayedDateHeight(),
				_visibleAreaTop + skip)
				+ st::msgServiceMargin.top();

			// Do not let the bar go below the single-bar messages pack bottom line.
			int barHeight = st::msgServicePadding.bottom() + st::msgServiceFont->height + st::msgServicePadding.top();
			barTop = std::min(barTop, lowestInOneBunchItemBottom - barHeight);

			// Call the template callback function that was passed
			// and return if it finished everything it needed.
			if (!method(view, itemtop, barTop)) {
				return false;
			}
		}

		// Forget the found bottom of the pack, search for the next one from scratch.
		if (!view->isInOneBunchWithPrevious()) {
			lowestInOneBunchItemBottom = -1;
		}

		return true;
	};

	enumerateItems<EnumItemsDirection::BottomToTop>(barCallback);
}

template void HistoryInner::enumerateDates(Tgw::ListTouch::Floating);
template void HistoryInner::enumerateForumThreadBars(Tgw::ListTouch::Floating);

auto HistoryInner::computeRenderSelection(
		not_null<const SelectedItems*> selected,
		not_null<Element*> view) const -> RenderSelectionState {
	auto result = RenderSelectionState();
	if (view->isHiddenByGroup()) {
		return result;
	}
	const auto item = view->data();
	const auto itemSelection = [&](not_null<HistoryItem*> item) {
		return selected->contains(item);
	};
	if (const auto group = session().data().groups().find(item)) {
		auto allFullSelected = true;
		if (group->items.front() != item) {
			return result;
		}
		const auto count = int(group->items.size());
		for (auto i = 0; i != count; ++i) {
			if (itemSelection(group->items[i])) {
				result.selection = AddGroupItemSelection(result.selection, i);
			} else {
				allFullSelected = false;
			}
		}
		if (allFullSelected) {
			result.selection = FullSelection;
			result.fullMessageSelected = true;
		}
		return result;
	}
	if (itemSelection(item)) {
		result.selection = FullSelection;
		result.fullMessageSelected = true;
	}
	return result;
}

auto HistoryInner::itemRenderSelection(
		not_null<Element*> view,
		int selfromy,
		int seltoy) const -> RenderSelectionState {
	auto result = RenderSelectionState();
	const auto item = view->data();
	const auto y = view->block()->y() + view->y();
	if (y >= selfromy && y < seltoy) {
		if (_dragSelecting && item->canBeSelected()) {
			result.selection = FullSelection;
			result.fullMessageSelected = true;
		}
		return result;
	} else if (!_selected.empty()) {
		return computeRenderSelection(&_selected, view);
	} else if (item == _selectedTextItem) {
		result.selection = _selectedTextSelection.flatSelection();
		result.messageSelection = &_selectedTextSelection;
	}
	return result;
}

bool HistoryInner::hasSelectedText() const {
	return (_selectedTextItem != nullptr) && !hasSelectedItems();
}

void HistoryInner::clearTextSelection() {
	if (_selectedTextItem) {
		if (const auto view = viewByItem(_selectedTextItem)) {
			repaintItem(view);
		}
		_selectedTextItem = nullptr;
		_selectedTextSelection = MessageSelection();
		_selectedText = TextForMimeData();
	}
	_widgetSelection->clear();
}

void HistoryInner::setTextSelection(
		not_null<Element*> view,
		MessageSelection selection) {
	if (!selection.empty()) {
		ClickHandler::unpressed();
	}
	if (!_selected.empty()) {
		_selected.clear();
		_accessibilitySelectionAnchor = nullptr;
		_widget->updateTopBarSelection();
		_widget->update();
	}
	const auto item = view->data();
	if (_selectedTextItem != item) {
		clearTextSelection();
		_selectedTextItem = item;
	}
	_selectedTextSelection = selection;
	_selectedText = !selection.empty()
		? view->selectedText(selection)
		: TextForMimeData();
	repaintItem(view);
	if (!_wasSelectedText && !_selectedText.empty()) {
		_wasSelectedText = true;
		setFocus();
	}
}

TextSelection HistoryInner::getSelectedTextRange(
		not_null<HistoryItem*> item) const {
	if (!hasSelectedText()) {
		return TextSelection();
	} else if (_selectedTextItem == item) {
		return _selectedTextSelection.flatRangeForEdit();
	} else if (const auto view = viewByItem(_selectedTextItem)) {
		if (view->textItem() == item) {
			return _selectedTextSelection.flatRangeForEdit();
		}
	}
	return TextSelection();
}

auto HistoryInner::getSelectedTextSelection(
		not_null<HistoryItem*> item) const -> MessageSelection {
	return hasSelectedText() && (_selectedTextItem == item)
		? _selectedTextSelection
		: MessageSelection();
}

bool HistoryInner::isPressInSelectedText(
		not_null<const Element*> view,
		TextState state) const {
	return (_selectedTextItem == _mouseActionItem)
		&& hasSelectedText()
		&& view->selectionContains(_selectedTextSelection, state);
}

auto HistoryInner::selectedItemsForExport() const
-> std::vector<not_null<HistoryItem*>> {
	auto result = std::vector<not_null<HistoryItem*>>();
	result.reserve(_selected.size());
	for (const auto &item : _selected) {
		result.push_back(item);
	}
	ranges::sort(result, {}, [](not_null<HistoryItem*> item) {
		return item->fullId();
	});
	return result;
}

void HistoryInner::paintEmpty(
		QPainter &p,
		not_null<const Ui::ChatStyle*> st,
		int width,
		int height) {
	if (!_emptyPainter) {
		_emptyPainter = std::make_unique<HistoryView::EmptyPainter>(
			_history);
	}
	_emptyPainter->paint(p, st, width, height);
}

Ui::ChatPaintContext HistoryInner::preparePaintContext(
		const QRect &clip) const {
	const auto visibleAreaPositionGlobal = mapToGlobal(
		QPoint(0, _visibleAreaTop));
	return _controller->preparePaintContext({
		.theme = _theme.get(),
		.clip = clip,
		.visibleAreaPositionGlobal = visibleAreaPositionGlobal,
		.visibleAreaTop = _visibleAreaTop,
		.visibleAreaWidth = width(),
		.visibleAreaHeight = _visibleAreaBottom - _visibleAreaTop,
	});
}

void HistoryInner::startEffectOnRead(not_null<HistoryItem*> item) {
	if (item->history() == _history) {
		if (const auto view = item->mainView()) {
			_emojiInteractions->playEffectOnRead(view);
		}
	}
}

void HistoryInner::paintEvent(QPaintEvent *e) {
	const auto overlapped = _controller->contentOverlapped(this, e);
	const auto pendingResized = hasPendingResizedItems();
	refreshReadMetricsScreen();
	if (overlapped || pendingResized) {
		return;
	} else if (_recountedAfterPendingResizedItems) {
		_recountedAfterPendingResizedItems = false;
		mouseActionUpdate();
	}

	auto p = QPainter(this);
	auto clip = e->rect();

	auto context = preparePaintContext(clip);
	context.gestureHorizontal = _gestureHorizontal;
	context.highlightPathCache = &_highlightPathCache;
	_pathGradient->startFrame(
		0,
		width(),
		std::min(st::msgMaxWidth / 2, width() / 2));

	const auto historyDisplayedEmpty = _history->isDisplayedEmpty()
		&& (!_migrated || _migrated->isDisplayedEmpty());
	if (const auto view = _aboutView ? _aboutView->view() : nullptr) {
		if (clip.y() < _aboutView->top + _aboutView->height
			&& clip.y() + clip.height() > _aboutView->top) {
			const auto top = _aboutView->top;
			context.translate(0, -top);
			const auto selection = computeRenderSelection(&_selected, view);
			context.selection = selection.selection;
			context.fullMessageSelected = selection.fullMessageSelected;
			context.messageSelection = selection.messageSelection;
			p.translate(0, top);
			view->draw(p, context);
			context.translate(0, top);
			p.translate(0, -top);
		}
	} else if (historyDisplayedEmpty) {
		paintEmpty(p, context.st, width(), height());
	} else {
		_emptyPainter = nullptr;
	}

	const auto mtop = migratedTop();
	const auto htop = historyTop();
	if (historyDisplayedEmpty || (mtop < 0 && htop < 0)) {
		return;
	}

	_translateTracker->startBunch();
	const auto metricsStale = base::take(_readMetricsStale);
	if (metricsStale) {
		_readMetricsTracker->startBatch(_visibleAreaTop, _visibleAreaBottom);
	}
	auto readTill = (HistoryItem*)nullptr;
	auto readContents = base::flat_set<not_null<HistoryItem*>>();
	auto startEffects = base::flat_set<not_null<const Element*>>();
	auto startInteractions = base::flat_set<not_null<const Element*>>();
	const auto markingAsViewed = _widget->markingContentsRead();
	const auto guard = gsl::finally([&] {
		if (_pinnedItem) {
			_translateTracker->add(_pinnedItem);
		}
		if (metricsStale) {
			_readMetricsTracker->endBatch();
		}
		_translateTracker->finishBunch();
		if (!startEffects.empty()) {
			for (const auto &view : startEffects) {
				_emojiInteractions->playEffectOnRead(view);
			}
		}
		if (!startInteractions.empty()) {
			for (const auto &view : startInteractions) {
				_animatedStickersPlayed.emplace(view->data());
				_controller->emojiInteractions().startAutoplay(view);
			}
		}
		if (readTill && _widget->markingMessagesRead()) {
			session().data().histories().readInboxTill(readTill);
		}
		if (markingAsViewed && !readContents.empty()) {
			session().api().markContentsRead(readContents);
		}
		_userpicsCache.clear();
	});

	const auto processPainted = [&](
			not_null<Element*> view,
			int top,
			int height) {
		_translateTracker->add(view);
		const auto item = view->data();
		if (metricsStale && height > 0) {
			_readMetricsTracker->push(item, top, height);
		}
		const auto isSponsored = item->isSponsored();
		const auto isUnread = !item->out()
			&& item->unread(_history)
			&& (item->history() == _history);
		const auto withReaction = item->hasUnreadReaction();
		const auto yShown = [&](int y) {
			return (_visibleAreaBottom >= y && _visibleAreaTop <= y);
		};
		const auto unreadShown = [&] {
			return _history->peer->isBroadcast()
				? yShown(top + height * 4 / 5)
				: (_visibleAreaBottom > top
					&& _visibleAreaTop < top + height);
		};
		const auto markShown = isSponsored
			? view->markSponsoredViewed(_visibleAreaBottom - top)
			: withReaction
			? yShown(top + context.reactionInfo->position.y())
			: isUnread
			? unreadShown()
			: yShown(top + height / 2);
		if (markShown) {
			if (isSponsored) {
				session().sponsoredMessages().view(item->fullId());
			} else if (isUnread) {
				readTill = item;
			}
			if (markingAsViewed && item->hasUnwatchedEffect()) {
				startEffects.emplace(view);
			}
			if (markingAsViewed
				&& !item->out()
				&& !_animatedStickersPlayed.contains(item)
				&& !PowerSaving::On(PowerSaving::kEmojiChat)
				&& HistoryView::CanPlayEmojiInteraction(view)
				&& session().emojiStickersPack().hasAnimationsFor(item)) {
				startInteractions.emplace(view);
			}
			if (markingAsViewed && item->hasViews()) {
				session().api().views().scheduleIncrement(item);
			}
			if (withReaction) {
				readContents.insert(item);
			} else if (item->isUnreadMention()
				&& !item->isUnreadMedia()) {
				readContents.insert(item);
				if (markingAsViewed) {
					_widget->enqueueMessageHighlight({ item });
				}
			}
			if (item->hasUnreadPollVote()) {
				readContents.insert(item);
			}
		}
		session().data().reactions().poll(item, context.now);
		if (item->hasUnpaidContent()) {
			session().api().views().pollExtendedMedia(item);
		}
		_reactionsManager->recordCurrentReactionEffect(
			item->fullId(),
			QPoint(0, top));
	};

	adjustCurrent(clip.top());

	const auto drawToY = clip.y() + clip.height();

	auto selfromy = itemTop(_dragSelFrom);
	auto seltoy = itemTop(_dragSelTo);
	if (selfromy < 0 || seltoy < 0) {
		selfromy = seltoy = -1;
	} else {
		seltoy += _dragSelTo->height();
	}

	const auto hdrawtop = historyDrawTop();
	if (mtop >= 0) {
		auto iBlock = (_curHistory == _migrated ? _curBlock : (_migrated->blocks.size() - 1));
		auto block = _migrated->blocks[iBlock].get();
		auto iItem = (_curHistory == _migrated ? _curItem : (block->messages.size() - 1));
		auto view = block->messages[iItem].get();
		auto top = mtop + block->y() + view->y();

		auto nextGapIndex = 0;
		auto collapseShift = 0;
		for (; nextGapIndex < int(collapseGaps().size()); ++nextGapIndex) {
			const auto &gap = collapseGaps()[nextGapIndex];
			if (top < gap.absY) break;
			collapseShift += gap.height;
		}
		top += collapseShift;

		context.translate(0, -top);
		p.translate(0, top);
		if (context.clip.y() < view->height()) while (top < drawToY) {
			while (nextGapIndex < int(collapseGaps().size())) {
				const auto &gap = collapseGaps()[nextGapIndex];
				if (top - collapseShift < gap.absY) break;
				top += gap.height;
				collapseShift += gap.height;
				context.translate(0, -gap.height);
				p.translate(0, gap.height);
				++nextGapIndex;
			}

			const auto height = view->height();
			context.reactionInfo
				= _reactionsManager->currentReactionPaintInfo();
			context.outbg = view->hasOutLayout();
			const auto selection = itemRenderSelection(
				view,
				selfromy - mtop,
				seltoy - mtop);
			context.selection = selection.selection;
			context.fullMessageSelected = selection.fullMessageSelected;
			context.messageSelection = selection.messageSelection;
			context.highlight = _widget->itemHighlight(view->data());
			view->draw(p, context);
			processPainted(view, top, height);

			top += height;
			context.translate(0, -height);
			p.translate(0, height);

			++iItem;
			if (iItem == block->messages.size()) {
				iItem = 0;
				++iBlock;
				if (iBlock == _migrated->blocks.size()) {
					break;
				}
				block = _migrated->blocks[iBlock].get();
			}
			view = block->messages[iItem].get();
		}
		context.translate(0, top);
		p.translate(0, -top);
	}
	if (htop >= 0) {
		auto iBlock = (_curHistory == _history ? _curBlock : 0);
		auto block = _history->blocks[iBlock].get();
		auto iItem = (_curHistory == _history ? _curItem : 0);
		auto view = block->messages[iItem].get();
		auto top = htop + block->y() + view->y();

		auto nextGapIndex = 0;
		auto collapseShift = 0;
		for (; nextGapIndex < int(collapseGaps().size()); ++nextGapIndex) {
			const auto &gap = collapseGaps()[nextGapIndex];
			if (top < gap.absY) break;
			collapseShift += gap.height;
		}
		top += collapseShift;

		context.clip = clip.intersected(
			QRect(0, hdrawtop, width(), clip.top() + clip.height()));
		context.translate(0, -top);
		p.translate(0, top);
		const auto &sendingAnimation = _controller->sendingAnimation();
		while (top < drawToY) {
			while (nextGapIndex < int(collapseGaps().size())) {
				const auto &gap = collapseGaps()[nextGapIndex];
				if (top - collapseShift < gap.absY) break;
				top += gap.height;
				collapseShift += gap.height;
				context.translate(0, -gap.height);
				p.translate(0, gap.height);
				++nextGapIndex;
			}

			const auto height = view->height();
			const auto item = view->data();
			if ((context.clip.y() < height)
				&& (hdrawtop < top + height)
				&& !sendingAnimation.hasAnimatedMessage(item)) {
				context.reactionInfo
					= _reactionsManager->currentReactionPaintInfo();
				context.outbg = view->hasOutLayout();
				const auto selection = itemRenderSelection(
					view,
					selfromy - htop,
					seltoy - htop);
				context.selection = selection.selection;
				context.fullMessageSelected = selection.fullMessageSelected;
				context.messageSelection = selection.messageSelection;
				context.highlight = _widget->itemHighlight(item);
				view->draw(p, context);
				processPainted(view, top, height);
			}
			top += height;
			context.translate(0, -height);
			p.translate(0, height);

			++iItem;
			if (iItem == block->messages.size()) {
				iItem = 0;
				++iBlock;
				if (iBlock == _history->blocks.size()) {
					break;
				}
				block = _history->blocks[iBlock].get();
			}
			view = block->messages[iItem].get();
		}
		context.translate(0, top);
		p.translate(0, -top);
	}

	enumerateUserpics([&](not_null<Element*> view, int userpicTop) {
		// stop the enumeration if the userpic is below the painted rect
		if (userpicTop >= clip.top() + clip.height()) {
			return false;
		}

		// paint the userpic if it intersects the painted rect
		if (userpicTop + st::msgPhotoSize > clip.top()) {
			const auto item = view->data();
			const auto shift = context.gestureHorizontal.visualTranslationFor(
				item->id.bare);
			if (shift) {
				p.translate(shift, 0);
				update(
					QRect(
						st::historyPhotoLeft + std::min(shift, 0),
						userpicTop,
						st::msgPhotoSize + std::abs(shift),
						st::msgPhotoSize));
			}
			if (const auto from = item->displayFrom()) {
				Dialogs::Ui::PaintUserpic(
					p,
					from,
					validateVideoUserpic(from),
					_userpics[from],
					st::historyPhotoLeft,
					userpicTop,
					width(),
					st::msgPhotoSize,
					context.paused);
			} else if (const auto info = item->displayHiddenSenderInfo()) {
				if (info->customUserpic.empty()) {
					info->emptyUserpic.paintCircle(
						p,
						st::historyPhotoLeft,
						userpicTop,
						width(),
						st::msgPhotoSize);
				} else {
					auto &userpic = _hiddenSenderUserpics[item->id];
					const auto valid = info->paintCustomUserpic(
						p,
						userpic,
						st::historyPhotoLeft,
						userpicTop,
						width(),
						st::msgPhotoSize);
					if (!valid) {
						info->customUserpic.load(&session(), item->fullId());
					}
				}
			} else {
				Unexpected("Corrupt forwarded information in message.");
			}
			if (shift) {
				p.translate(-shift, 0);
			}
		}
		return true;
	});

	const auto dateHeight = st::msgServicePadding.bottom()
		+ st::msgServiceFont->height
		+ st::msgServicePadding.top();
	auto scrollDateOpacity = _scrollDateOpacity.value(_scrollDateShown ? 1. : 0.);
	enumerateDates([&](not_null<Element*> view, int itemtop, int dateTop) {
		// stop the enumeration if the date is above the painted rect
		if (dateTop + dateHeight <= clip.top()) {
			return false;
		}

		const auto displayDate = view->displayDate();
		auto dateInPlace = displayDate;
		if (dateInPlace) {
			const auto correctDateTop = itemtop + st::msgServiceMargin.top();
			dateInPlace = (dateTop < correctDateTop + dateHeight);
		}

		// paint the date if it intersects the painted rect
		if (dateTop < clip.top() + clip.height()) {
			auto opacity = dateInPlace ? 1. : scrollDateOpacity;
			if (opacity > 0.) {
				p.setOpacity(opacity);
				const auto dateY = dateTop - st::msgServiceMargin.top();
				if (const auto date = view->Get<HistoryView::DateBadge>()) {
					date->paint(p, context.st, dateY, _contentWidth, _isChatWide);
				} else {
					HistoryView::ServiceMessagePainter::PaintDate(
						p,
						context.st,
						view->dateTime(),
						dateY,
						_contentWidth,
						_isChatWide);
				}
			}
		}
		return true;
	});
	p.setOpacity(1.);

	enumerateForumThreadBars([&](not_null<Element*> view, int itemtop, int barTop) {
		// stop the enumeration if the bar is above the painted rect
		if (barTop + dateHeight <= clip.top()) {
			return false;
		}

		const auto displayBar = view->displayForumThreadBar();
		auto barInPlace = displayBar;
		if (barInPlace) {
			const auto correctBarTop = itemtop + view->displayedDateHeight() + st::msgServiceMargin.top();
			barInPlace = (barTop < correctBarTop + st::msgServiceMargin.top());
		}

		// paint the bar if it intersects the painted rect
		if (barTop < clip.top() + clip.height()) {
			const auto barY = barTop - st::msgServiceMargin.top();
			if (const auto bar = view->Get<HistoryView::ForumThreadBar>()) {
				bar->paint(p, context.st, barY, _contentWidth, _isChatWide, !barInPlace);
			} else {
				_forumThreadBarWidth = HistoryView::ForumThreadBar::PaintForGetWidth(
					p,
					context.st,
					view,
					_forumThreadBarUserpicView,
					barY,
					_contentWidth,
					_isChatWide);
			}
		}
		return true;
	});

	_replyButtonManager->paint(p, context);
	_reactionsManager->paint(p, context);
}

bool HistoryInner::eventHook(QEvent *e) {
	if (e->type() == QEvent::ShortcutOverride
		&& Ui::ScreenReaderModeActive()
		&& _accessibilityFocusedItem) {
		const auto k = static_cast<QKeyEvent*>(e);
		const auto modifiers = k->modifiers()
			& ~(Qt::KeypadModifier | Qt::GroupSwitchModifier);
		if (k->key() == Qt::Key_R
			&& (modifiers == Qt::AltModifier
				|| modifiers == (Qt::AltModifier | Qt::ShiftModifier))) {
			k->accept();
			return true;
		}
	} else if (e->type() == QEvent::TouchBegin
		|| e->type() == QEvent::TouchUpdate
		|| e->type() == QEvent::TouchEnd
		|| e->type() == QEvent::TouchCancel) {
		QTouchEvent *ev = static_cast<QTouchEvent*>(e);
		if (ev->device()->type() == base::TouchDevice::TouchScreen) {
			touchEvent(ev);
			return true;
		}
	}
	return RpWidget::eventHook(e);
}

int HistoryInner::SelectionViewOffset(
		not_null<const HistoryInner*> inner,
		not_null<const Element*> view) {
	if (inner->_lastInSelectionMode) {
		const auto translation
			= Element::AdditionalSpaceForSelectionCheckbox(view);
		const auto progress = inner->_inSelectionModeAnimation.value(1.);
		return translation * progress;
	}
	return 0;
}

HistoryInner::VideoUserpic *HistoryInner::validateVideoUserpic(
		not_null<PeerData*> peer) {
	if (!peer->isPremium()
		|| peer->userpicPhotoUnknown()
		|| !peer->userpicHasVideo()) {
		_videoUserpics.remove(peer);
		return nullptr;
	}
	const auto i = _videoUserpics.find(peer);
	if (i != end(_videoUserpics)) {
		return i->second.get();
	}
	const auto repaint = [=] {
		if (hasPendingResizedItems()) {
			return;
		}
		enumerateUserpics([&](not_null<Element*> view, int userpicTop) {
			// stop the enumeration if the userpic is below the painted rect
			if (userpicTop >= _visibleAreaBottom) {
				return false;
			}

			// repaint the userpic if it intersects the painted rect
			if (userpicTop + st::msgPhotoSize > _visibleAreaTop) {
				if (const auto from = view->data()->displayFrom()) {
					if (from == peer) {
						rtlupdate(
							st::historyPhotoLeft,
							userpicTop,
							st::msgPhotoSize,
							st::msgPhotoSize);
					}
				}
			}
			return true;
		});
	};
	return _videoUserpics.emplace(peer, std::make_unique<VideoUserpic>(
		peer,
		repaint
	)).first->second.get();
}

void HistoryInner::onTouchScrollTimer() {
	auto nowTime = crl::now();
	if (_touchScrollState == Ui::TouchScrollState::Acceleration
		&& _touchWaitingAcceleration
		&& (nowTime - _touchAccelerationTime) > 40) {
		_touchScrollState = Ui::TouchScrollState::Manual;
		touchResetSpeed();
	} else if (_touchScrollState == Ui::TouchScrollState::Auto
		|| _touchScrollState == Ui::TouchScrollState::Acceleration) {
		int32 elapsed = int32(nowTime - _touchTime);
		QPoint delta = _touchSpeed * elapsed / 1000;
		const auto consumedHorizontal = consumeScrollAction(
			delta,
			Qt::NoScrollPhase);
		if (consumedHorizontal) {
			_horizontalScrollLocked = true;
		} else if (!_horizontalScrollLocked && delta.y()) {
			Tgw::ListScroll::Input(_widget);
		}
		const auto weak = base::make_weak(this);
		const auto hasScrolled = consumedHorizontal
			|| (!_horizontalScrollLocked && _touchElastic.fling(delta));
		if (!weak) {
			return;
		}

		if (_touchSpeed.isNull() || !hasScrolled) {
			_touchScrollState = Ui::TouchScrollState::Manual;
			_touchScroll = false;
			_horizontalScrollLocked = false;
			_touchScrollTimer.cancel();
			_touchElastic.finish();
			if (!weak) {
				return;
			}
		} else {
			_touchTime = nowTime;
		}
		touchDeaccelerate(elapsed);
	}
}

void HistoryInner::touchUpdateSpeed() {
	HistoryView::UpdateTouchSpeed(
		_touchSpeed,
		_touchSpeedTime,
		_touchPrevPos,
		_touchPrevPosValid,
		_touchPos,
		_touchScrollState);
}

void HistoryInner::touchResetSpeed() {
	_touchSpeed = QPoint();
	_touchPrevPosValid = false;
}

void HistoryInner::touchDeaccelerate(int32 elapsed) {
	int32 x = _touchSpeed.x();
	int32 y = _touchSpeed.y();
	_touchSpeed.setX((x == 0)
		? x
		: (x > 0)
		? std::max(0, x - elapsed)
		: std::min(0, x + elapsed));
	_touchSpeed.setY((y == 0)
		? y
		: (y > 0)
		? std::max(0, y - elapsed)
		: std::min(0, y + elapsed));
}

void HistoryInner::touchEvent(QTouchEvent *e) {
	const auto bridge = Tgw::TouchBridge();
	if (e->type() == QEvent::TouchCancel) { // cancel
		if (!_touchInProgress) {
			return;
		}
		_touchInProgress = false;
		_touchSelectTimer.cancel();
		_touchScroll = _touchSelect = false;
		_horizontalScrollLocked = false;
		_touchScrollState = Ui::TouchScrollState::Manual;
		_touchScrollTimer.cancel();
		touchResetSpeed();
		_touchMaybeSelecting = false;
		mouseActionCancel();
		_widgetTouch->cancel();
		_touchElastic.finish(true);
		return;
	}

	if (!e->touchPoints().isEmpty()) {
		_touchPrevPos = _touchPos;
		_touchPos = e->touchPoints().cbegin()->screenPos().toPoint();
	}
	registerReadMetricsActivity();

	switch (e->type()) {
	case QEvent::TouchBegin: {
		_widgetSelection->dismiss();
		if (_menu) {
			e->accept();
			return; // ignore mouse press, that was hiding context menu
		}
		_widgetTouch->retire();
		if (_touchInProgress || e->touchPoints().isEmpty()) {
			return;
		}

		_touchInProgress = true;
		_horizontalScrollLocked = false;
		if (_touchScrollState == Ui::TouchScrollState::Auto) {
			_touchMaybeSelecting = false;
			_touchScrollState = Ui::TouchScrollState::Acceleration;
			_touchWaitingAcceleration = true;
			_touchAccelerationTime = crl::now();
			touchUpdateSpeed();
			_touchStart = _touchPos;
		} else {
			_touchScroll = false;
			if (!_widgetTouch->begin(_touchPos)) {
				_touchMaybeSelecting = true;
				_touchSelectTimer.callOnce(QApplication::startDragTime());
			}
		}
		_touchSelect = false;
		_touchStart = _touchPrevPos = _touchPos;
	} break;

	case QEvent::TouchUpdate: {
		if (!_touchInProgress) {
			return;
		}
		const auto widget = _widgetTouch->update(_touchPos);
		if (widget == false) {
			return;
		} else if (_touchSelect) {
			mouseActionUpdate(_touchPos);
		} else if (!_touchScroll
			&& widget.value_or((_touchPos - _touchStart).manhattanLength()
				>= QApplication::startDragDistance())) {
			_touchSelectTimer.cancel();
			_touchMaybeSelecting = false;
			_touchScroll = true;
			_touchElastic.start(_touchPos - _touchStart);
			touchUpdateSpeed();
		}
		if (_touchScroll) {
			if (_touchScrollState == Ui::TouchScrollState::Manual) {
				touchScrollUpdated(_touchPos);
			} else if (_touchScrollState == Ui::TouchScrollState::Acceleration) {
				touchUpdateSpeed();
				_touchAccelerationTime = crl::now();
				if (_touchSpeed.isNull()) {
					_touchScrollState = Ui::TouchScrollState::Manual;
				}
			}
		}
	} break;

	case QEvent::TouchEnd: {
		if (!_touchInProgress) {
			return;
		}
		_touchInProgress = false;
		const auto notMoved = (_touchPos - _touchStart).manhattanLength()
			< QApplication::startDragDistance();
		auto weak = base::make_weak(this);
		const auto widget = _widgetTouch->end(_touchPos);
		_touchScroll = widget.value_or(_touchScroll);
		if (_touchSelect) {
			if (notMoved || _touchMaybeSelecting.current()) {
				mouseActionFinish(_touchPos, Qt::RightButton, true);
				auto contextMenu = QContextMenuEvent(
					QContextMenuEvent::Mouse,
					mapFromGlobal(_touchPos),
					_touchPos);
				showContextMenu(&contextMenu, true);
			}
			_touchScroll = false;
		} else if (_touchScroll) {
			_touchElastic.release();
			if (!weak) {
				return;
			}
			if (_touchScrollState == Ui::TouchScrollState::Manual) {
				_touchScrollState = Ui::TouchScrollState::Auto;
				_touchPrevPosValid = false;
				_touchScrollTimer.callEach(15);
				_touchTime = crl::now();
			} else if (_touchScrollState == Ui::TouchScrollState::Auto) {
				_touchScrollState = Ui::TouchScrollState::Manual;
				_horizontalScrollLocked = false;
				_touchScroll = false;
				touchResetSpeed();
				_touchElastic.finish();
			} else if (_touchScrollState == Ui::TouchScrollState::Acceleration) {
				_touchScrollState = Ui::TouchScrollState::Auto;
				_touchWaitingAcceleration = false;
				_touchPrevPosValid = false;
			}
		} else if (notMoved && !widget) { // One short tap is like left mouse click.
			mouseActionStart(_touchPos, Qt::LeftButton, true);
			mouseActionFinish(_touchPos, Qt::LeftButton, true);
		}
		if (weak) {
			_touchSelectTimer.cancel();
			_touchMaybeSelecting = false;
			_touchSelect = false;
		}
	} break;
	}
}

void HistoryInner::mouseMoveEvent(QMouseEvent *e) {
	static auto lastGlobalPosition = e->globalPos();
	auto reallyMoved = (lastGlobalPosition != e->globalPos());
	if (_middleClickAutoscroll.active()) {
		if (reallyMoved) {
			_mouseActive = true;
			lastGlobalPosition = e->globalPos();
		}
		e->accept();
		return;
	}
	auto buttonsPressed = (e->buttons() & (Qt::LeftButton | Qt::MiddleButton));
	if (!buttonsPressed && _mouseAction != MouseAction::None) {
		mouseReleaseEvent(e);
	}
	if (reallyMoved) {
		_mouseActive = true;
		registerReadMetricsActivity();
		lastGlobalPosition = e->globalPos();
		if (!buttonsPressed || (_scrollDateLink && ClickHandler::getPressed() == _scrollDateLink)) {
			keepScrollDateForNow();
		}
	}
	mouseActionUpdate(e->globalPos());
}

void HistoryInner::mouseActionUpdate(const QPoint &screenPos) {
	_mousePosition = screenPos;
	mouseActionUpdate();
}

void HistoryInner::touchScrollUpdated(const QPoint &screenPos) {
	_touchPos = screenPos;
	if (consumeScrollAction(_touchPos - _touchPrevPos, Qt::NoScrollPhase)) {
		_horizontalScrollLocked = true;
	} else if (!_horizontalScrollLocked) {
		if ((_touchPos - _touchPrevPos).y()) {
			Tgw::ListScroll::Input(_widget);
		}
		if (!_touchElastic.drag(_touchPos - _touchPrevPos)) {
			return;
		}
	}
	touchUpdateSpeed();
}

QPoint HistoryInner::mapPointToItem(QPoint p, const Element *view) const {
	if (view) {
		return p - QPoint(SelectionViewOffset(this, view), itemTop(view));
	}
	return QPoint();
}

QPoint HistoryInner::mapPointToItem(
		QPoint p,
		const HistoryItem *item) const {
	if (const auto view = viewByItem(item)) {
		return mapPointToItem(p, view);
	}
	return QPoint();
}

not_null<HistoryItem*> HistoryInner::lookupItemByPoint(
		QPoint point,
		not_null<Element*> view) const {
	return HistoryView::LookupItemByPoint(view, mapPointToItem(point, view));
}

void HistoryInner::mousePressEvent(QMouseEvent *e) {
	_widgetSelection->listPress(e->button(), bool(_menu));
	if (_menu) {
		e->accept();
		return; // ignore mouse press, that was hiding context menu
	}
	if (_overlayHost) {
		_overlayHost->handleClickOutside(e->pos());
	}
	if (_middleClickAutoscroll.active()) {
		_middleClickAutoscroll.stop();
		e->accept();
		return;
	}
	if (e->button() == Qt::MiddleButton) {
		mouseActionCancel();
		ClickHandler::unpressed();
		_middleClickAutoscroll.toggleOrBeginHold(e->globalPos());
		e->accept();
		return;
	}
	_mouseActive = true;
	registerReadMetricsActivity();
	mouseActionStart(e->globalPos(), e->button());
}

void HistoryInner::mouseActionStart(
		const QPoint &screenPos,
		Qt::MouseButton button,
		bool fromTouch) {
	mouseActionUpdate(screenPos);
	if (button != Qt::LeftButton) {
		_widgetTouch->mousePress(button);
		return;
	}

	ClickHandler::pressed();
	_widgetSelection->press();
	if (Element::Pressed() != Element::Hovered()) {
		repaintItem(Element::Pressed());
		Element::Pressed(Element::Hovered());
		repaintItem(Element::Pressed());
	}

	const auto mouseActionView = Element::Moused();
	_mouseAction = MouseAction::None;
	_mouseActionItem = mouseActionView
		? mouseActionView->data().get()
		: nullptr;
	_dragStartPosition = mapPointToItem(mapFromGlobal(screenPos), mouseActionView);
	_pressWasInactive = Ui::WasInactivePress(_controller->widget());
	if (_pressWasInactive) {
		Ui::MarkInactivePress(_controller->widget(), false);
	}

	const auto pressed = ClickHandler::getPressed();
	if (pressed
		&& (!Element::Hovered()
			|| !Element::Hovered()->allowTextSelectionByHandler(
				pressed,
				fromTouch))) {
		_mouseAction = MouseAction::PrepareDrag;
	} else if (hasSelectedItems()) {
		if (_dragStateItem
			&& _selected.find(_dragStateItem) != _selected.cend()
			&& Element::Hovered()) {
			_mouseAction = MouseAction::PrepareDrag; // start items drag
		} else if (!_pressWasInactive && !hasSelectRestriction()) {
			_mouseAction = MouseAction::PrepareSelect; // start items select
		}
	}
	if (_mouseAction == MouseAction::None && mouseActionView) {
		TextState dragState;
		const auto validStartPoint = ((screenPos - _trippleClickPoint)
			.manhattanLength() < QApplication::startDragDistance());
		StateRequest request;
		request.flags |= Ui::Text::StateRequest::Flag::LookupSymbol;
		dragState = mouseActionView->textState(_dragStartPosition, request);
		if (_trippleClickTimer.isActive()
			&& validStartPoint
			&& dragState.cursor == CursorState::Text) {
			_mouseTextAnchor = dragState;
			_mouseSelectType = TextSelectType::Paragraphs;
			setTextSelection(
				mouseActionView,
				mouseActionView->selectionFromStates(
					_mouseTextAnchor,
					dragState,
					_mouseSelectType));
			_mouseAction = MouseAction::Selecting;
			mouseActionUpdate(_mousePosition);
			_trippleClickTimer.callOnce(
				QApplication::doubleClickInterval());
		}
		if (_mouseSelectType != TextSelectType::Paragraphs) {
			if (Element::Pressed()) {
				if (isPressInSelectedText(mouseActionView, dragState)) {
					_mouseAction = MouseAction::PrepareDrag; // start text drag
				} else if (!_pressWasInactive) {
					if (_mouseCursorState == CursorState::Date) {
						_mouseAction = MouseAction::PrepareDrag; // start sticker drag or by-date drag
					} else if (!hasSelectedItems()) {
						_mouseTextAnchor = dragState;
						setTextSelection(
							mouseActionView,
							mouseActionView->selectionFromStates(
								_mouseTextAnchor,
								dragState,
								HistoryView::MouseTextSelectType(
									_mouseSelectType,
									_mouseTextAnchor)));
						_mouseAction = MouseAction::Selecting;
					} else if (!hasSelectRestriction()) {
						_mouseAction = MouseAction::PrepareSelect;
					}
				}
			} else if (!_pressWasInactive && !hasSelectRestriction()) {
				_mouseAction = MouseAction::PrepareSelect; // start items select
			}
		}
	}

	if (!_mouseActionItem) {
		_mouseAction = MouseAction::None;
	} else if (_mouseAction == MouseAction::None) {
		_mouseActionItem = nullptr;
	}
}

void HistoryInner::mouseActionCancel() {
	_mouseActionItem = nullptr;
	_dragStateItem = nullptr;
	_mouseAction = MouseAction::None;
	_mouseTextAnchor = TextState();
	_dragStartPosition = QPoint(0, 0);
	_dragSelFrom = _dragSelTo = nullptr;
	_dragSelecting = false;
	_wasSelectedText = false;
	_selectScroll.cancel();
}

std::unique_ptr<QMimeData> HistoryInner::prepareDrag() {
	if (_mouseAction != MouseAction::Dragging) {
		return nullptr;
	}

	const auto pressedHandler = ClickHandler::getPressed();
	if (dynamic_cast<VoiceSeekClickHandler*>(pressedHandler.get())
		|| hasCopyRestriction()) {
		return nullptr;
	}

	const auto pressedView = viewByItem(_mouseActionItem);
	bool uponSelected = false;
	if (pressedView) {
		if (hasSelectedItems()) {
			uponSelected = _mouseActionItem
				&& (_selected.find(_mouseActionItem) != _selected.cend());
		} else {
			StateRequest request;
			request.flags |= Ui::Text::StateRequest::Flag::LookupSymbol;
			auto dragState = pressedView->textState(_dragStartPosition, request);
			uponSelected = isPressInSelectedText(pressedView, dragState);
		}
	}
	if (uponSelected && hasCopyRestrictionForSelected()) {
		return nullptr;
	}
	auto urls = QList<QUrl>();
	const auto selectedText = [&] {
		if (uponSelected) {
			return getSelectedText();
		} else if (pressedHandler) {
			//if (!sel.isEmpty() && sel.at(0) != '/' && sel.at(0) != '@' && sel.at(0) != '#') {
			//	urls.push_back(QUrl::fromEncoded(sel.toUtf8())); // Google Chrome crashes in Mac OS X O_o
			//}
			return TextForMimeData::Simple(pressedHandler->dragText());
		}
		return TextForMimeData();
	}();
	if (auto mimeData = TextUtilities::MimeDataFromText(selectedText)) {
		updateDragSelection(nullptr, nullptr, false);
		_selectScroll.cancel();

		if (!urls.isEmpty()) {
			mimeData->setUrls(urls);
		}
		if (uponSelected && !_controller->adaptive().isOneColumn()) {
			auto selectedState = getSelectionState();
			if (selectedState.count > 0 && selectedState.count == selectedState.canForwardCount) {
				session().data().setMimeForwardIds(
					mimeData.get(),
					getSelectedForwardItems());
			}
		}
		return mimeData;
	} else if (pressedView) {
		const auto pressedItem = HistoryView::LookupItemByPoint(
			pressedView,
			_dragStartPosition);
		if (hasCopyRestriction(pressedItem)) {
			return nullptr;
		}
		auto forwardIds = MessageIdsList();
		const auto tryForwardSelection = uponSelected
			&& !_controller->adaptive().isOneColumn();
		const auto forwardSelectionState = tryForwardSelection
			? getSelectionState()
			: HistoryView::TopBarWidget::SelectedState();
		if (forwardSelectionState.count > 0
			&& (forwardSelectionState.count
				== forwardSelectionState.canForwardCount)) {
			forwardIds = getSelectedForwardItems();
		} else if (_mouseCursorState == CursorState::Date) {
			const auto item = _mouseActionItem;
			if (item && item->allowsForward()) {
				forwardIds = session().data().itemOrItsGroup(item);
			}
		} else if ((pressedView->isHiddenByGroup() && pressedHandler)
			|| (pressedView->media()
				&& pressedView->media()->dragItemByHandler(pressedHandler))) {
			const auto item = _dragStateItem
				? _dragStateItem
				: _mouseActionItem;
			if (item && item->allowsForward()) {
				forwardIds = MessageIdsList(1, item->fullId());
			}
		}

		auto photoData = HistoryView::PhotoDragData();
		if (pressedHandler) {
			const auto lnkDocument = reinterpret_cast<DocumentData*>(
				pressedHandler->property(
					kDocumentLinkMediaProperty).toULongLong());
			if (lnkDocument) {
				const auto filepath = lnkDocument->filepath(true);
				if (!filepath.isEmpty()) {
					urls.push_back(QUrl::fromLocalFile(filepath));
				}
			}
			const auto lnkPhoto = reinterpret_cast<PhotoData*>(
				pressedHandler->property(
					kPhotoLinkMediaProperty).toULongLong());
			if (lnkPhoto) {
				photoData = HistoryView::PreparePhotoDragData(lnkPhoto);
			}
		}

		auto result = std::make_unique<QMimeData>();
		const auto hasText = !uponSelected
			&& (_mouseCursorState == CursorState::Date)
			&& HistoryView::FillDragMimeWithMessageText(
				result.get(),
				pressedItem);
		if (!hasText
			&& forwardIds.empty()
			&& urls.isEmpty()
			&& photoData.image.isNull()) {
			return nullptr;
		}

		if (!forwardIds.empty()) {
			session().data().setMimeForwardIds(
				result.get(),
				std::move(forwardIds));
		}
		if (!urls.isEmpty()) {
			result->setUrls(urls);
		}
		HistoryView::FillDragMimeWithPhoto(
			result.get(),
			std::move(photoData));
		return result;
	}
	return nullptr;
}

void HistoryInner::performDrag() {
	// Fades started below must tick inside the drag's nested event loop.
	Ui::Animations::Manager::SetScheduleWithInvokeQueued(true);
	const auto guard = gsl::finally([] {
		Ui::Animations::Manager::SetScheduleWithInvokeQueued(false);
	});
	if (auto mimeData = prepareDrag()) {
		// This call enters event loop and can destroy any QObject.
		_reactionsManager->updateButton({});
		_replyButtonManager->updateButton({});
		_controller->widget()->launchDrag(
			std::move(mimeData),
			crl::guard(this, [=] { mouseActionUpdate(QCursor::pos()); }));
	}
}

void HistoryInner::itemRemoved(not_null<const HistoryItem*> item) {
	if (_pinnedItem == item) {
		_pinnedItem = nullptr;
	}
	if (_history != item->history() && _migrated != item->history()) {
		return;
	}
	if (_reactionsItem.current() == item) {
		_reactionsItem = nullptr;
	}
	_animatedStickersPlayed.remove(item);
	_reactionsManager->remove(item->fullId());
	_replyButtonManager->remove(item->fullId());

	if (_selectedTextItem == item) {
		clearTextSelection();
		_widget->updateTopBarSelection();
	}

	auto i = _selected.find(item);
	if (i != _selected.cend()) {
		_selected.erase(i);
		_widget->updateTopBarSelection();
	}

	if (_mouseActionItem == item) {
		mouseActionCancel();
	}
	if (_dragStateItem == item) {
		_dragStateItem = nullptr;
	}
	if (_accessibilityFocusedItem == item) {
		_accessibilityFocusedItem = nullptr;
		_accessibilityFocusedIndex = -1;
	}
	if (_accessibilitySelectionAnchor == item) {
		_accessibilitySelectionAnchor = nullptr;
	}
	_accessibilityIdentities.remove(item);
	_accessibilityDateIdentities.remove(item);

	if ((_dragSelFrom && _dragSelFrom->data() == item)
		|| (_dragSelTo && _dragSelTo->data() == item)) {
		_dragSelFrom = nullptr;
		_dragSelTo = nullptr;
		update();
	}
	if (_scrollDateLastItem && _scrollDateLastItem->data() == item) {
		_scrollDateLastItem = nullptr;
	}
	mouseActionUpdate();
}

void HistoryInner::viewRemoved(not_null<const Element*> view) {
	invalidateAccessibleElements();
	if (_overlayHost) {
		_overlayHost->viewGone(view);
	}
	const auto refresh = [&](auto &saved) {
		if (saved == view) {
			const auto now = viewByItem(view->data());
			saved = (now && now != view) ? now : nullptr;
		}
	};
	refresh(_dragSelFrom);
	refresh(_dragSelTo);
	refresh(_scrollDateLastItem);
}

void HistoryInner::mouseActionFinish(
		const QPoint &screenPos,
		Qt::MouseButton button,
		bool fromTouch) {
	mouseActionUpdate(screenPos);

	const auto toggleByHandler = [&](const ClickHandlerPtr &handler) {
		if (const auto view = viewByItem(_mouseActionItem)) {
			return view->toggleSelectionByHandlerClick(handler);
		}
		return false;
	};

	const auto pressed = ClickHandler::getPressed();
	const auto pressedView = Element::PressedLink();
	const auto keepFocus = !fromTouch
		&& pressedView
		&& pressedView->media()
		&& pressedView->media()->keepFocusByHandler(pressed);
	const auto wasPressed = bool(pressed);
	auto activated = ClickHandler::unpressed();
	_widgetSelection->release();
	if (const auto view = Element::HoveredLink()) {
		if (wasPressed && !activated && view == Element::Moused()) {
			const auto point = _widget->clampMousePosition(
				mapFromGlobal(_mousePosition));
			view->updatePressed(mapPointToItem(point, view));
		}
	}
	const auto pressedItemView = Element::Pressed();
	if (pressedItemView) {
		repaintItem(pressedItemView);
		Element::Pressed(nullptr);
	}

	const auto simpleSelectionChange = _mouseActionItem
		&& !_pressWasInactive
		&& (button != Qt::RightButton)
		&& (_mouseAction == MouseAction::PrepareSelect
			|| _mouseAction == MouseAction::PrepareDrag);
	const auto needItemSelectionToggle = simpleSelectionChange
		&& (!activated || toggleByHandler(activated))
		&& hasSelectedItems();
	const auto needTextSelectionClear = simpleSelectionChange
		&& hasSelectedText();

	_wasSelectedText = false;

	if (_mouseAction == MouseAction::Dragging || needItemSelectionToggle) {
		activated = nullptr;
	} else if (activated) {
		const auto pressedItemId = pressedItemView
			? pressedItemView->data()->fullId()
			: _mouseActionItem
			? _mouseActionItem->fullId()
			: FullMsgId();
		auto context = prepareClickHandlerContext(pressedItemId);
		context.preview = _linkPreview.handlers(
			this,
			_scroll,
			_controller,
			{ _history->peer->amMonoforumAdmin() ? nullptr : _history.get() },
			screenPos);
		mouseActionCancel();
		ActivateClickHandler(
			window(),
			activated,
			{ button, QVariant::fromValue(std::move(context)) });
		return;
	}
	if (needItemSelectionToggle) {
		clearTextSelection();
		const auto pointState = Element::Moused()
			? Element::Moused()->pointState(
				mapPointToItem(
					mapFromGlobal(_mousePosition),
					Element::Moused()))
			: HistoryView::PointState::Outside;
		if (pointState == HistoryView::PointState::GroupPart) {
			const auto exactItem = _dragStateItem
				? _dragStateItem
				: _mouseActionItem;
			if (exactItem && exactItem->canBeSelected()) {
				changeSelection(
					&_selected,
					exactItem,
					SelectAction::Invert);
				repaintItem(_mouseActionItem);
			} else {
				_selected.clear();
				update();
			}
		} else if (_mouseActionItem
			&& _mouseActionItem->canBeSelected()) {
			changeSelectionAsGroup(
				&_selected,
				_mouseActionItem,
				SelectAction::Invert);
			repaintItem(_mouseActionItem);
		} else {
			_selected.clear();
			update();
		}
	} else if (needTextSelectionClear) {
		clearTextSelection();
	} else if ((_mouseAction == MouseAction::PrepareSelect)
		&& !_pressWasInactive
		&& inSelectionMode().inSelectionMode) {
		changeSelectionAsGroup(
			&_selected,
			_mouseActionItem,
			SelectAction::Invert);
		repaintItem(_mouseActionItem);
	} else if (simpleSelectionChange
		&& _mouseCursorState == CursorState::Date
		&& !hasSelectRestriction()
		&& _dragStateItem
		&& _dragStateItem->canBeSelected()) {
		clearTextSelection();
		changeSelectionAsGroup(
			&_selected,
			_dragStateItem,
			SelectAction::Select);
		repaintItem(_mouseActionItem);
	} else if (_mouseAction == MouseAction::Selecting) {
		if (_dragSelFrom && _dragSelTo) {
			applyDragSelection();
			_dragSelFrom = _dragSelTo = nullptr;
		} else if (_selectedTextItem && !_pressWasInactive) {
			if (_selectedTextSelection.empty()) {
				clearTextSelection();
				_controller->widget()->setInnerFocus();
			}
		}
	}
	// A mouse action replaces whatever range the keyboard was building,
	// the next Shift+arrow re-anchors at the focused row.
	_accessibilitySelectionAnchor = nullptr;
	_mouseAction = MouseAction::None;
	_mouseActionItem = nullptr;
	_mouseSelectType = TextSelectType::Letters;
	_mouseTextAnchor = TextState();
	_selectScroll.cancel();
	_widget->updateTopBarSelection(keepFocus);

	if (QGuiApplication::clipboard()->supportsSelection()
		&& hasSelectedText()
		&& !_selectedTextSelection.empty()
		&& _selectedTextItem
		&& !hasCopyRestriction(_selectedTextItem)) {
		if (const auto view = viewByItem(_selectedTextItem)) {
			TextUtilities::SetClipboardText(
				view->selectedText(_selectedTextSelection),
				QClipboard::Selection);
		} else if (!_selectedText.empty()) {
			TextUtilities::SetClipboardText(
				_selectedText,
				QClipboard::Selection);
		}
	}
}

void HistoryInner::mouseReleaseEvent(QMouseEvent *e) {
	if (_middleClickAutoscroll.finishHold(e->button())) {
		e->accept();
		return;
	}
	if (_middleClickAutoscroll.active()) {
		_widgetTouch->mouseRelease(e->button());
		e->accept();
		return;
	}
	registerReadMetricsActivity();
	mouseActionFinish(e->globalPos(), e->button());
	_widgetTouch->mouseRelease(e->button());
	if (!rect().contains(e->pos())) {
		leaveEvent(e);
	}
}

void HistoryInner::mouseDoubleClickEvent(QMouseEvent *e) {
	registerReadMetricsActivity();
	mouseActionStart(e->globalPos(), e->button());

	const auto mouseActionView = viewByItem(_mouseActionItem);
	if (_mouseSelectType == TextSelectType::Letters
		&& mouseActionView
		&& ((_mouseAction == MouseAction::Selecting && hasSelectedText())
			|| (_mouseAction == MouseAction::None && !hasSelectedItems()))) {
		StateRequest request;
		request.flags |= Ui::Text::StateRequest::Flag::LookupSymbol;
		auto dragState = mouseActionView->textState(_dragStartPosition, request);
		if (dragState.cursor == CursorState::Text) {
			_mouseTextAnchor = dragState;
			_mouseSelectType = TextSelectType::Words;
			if (_mouseAction == MouseAction::None) {
				_mouseAction = MouseAction::Selecting;
				setTextSelection(
					mouseActionView,
					mouseActionView->selectionFromStates(
						_mouseTextAnchor,
						dragState,
						_mouseSelectType));
			}
			mouseMoveEvent(e);

			_trippleClickPoint = e->globalPos();
			_trippleClickTimer.callOnce(QApplication::doubleClickInterval());
		}
	}
	if (!ClickHandler::getActive()
		&& !ClickHandler::getPressed()
		&& (_mouseCursorState == CursorState::None
			|| _mouseCursorState == CursorState::Date)
		&& !inSelectionMode().inSelectionMode
		&& !_emptyPainter
		&& e->button() == Qt::LeftButton) {
		if (const auto view = Element::Moused()) {
			mouseActionCancel();
			switch (HistoryView::CurrentQuickAction()) {
			case HistoryView::DoubleClickQuickAction::Reply: {
				_widget->replyToMessage(view->data());
			} break;
			case HistoryView::DoubleClickQuickAction::React: {
				toggleFavoriteReaction(view);
			} break;
			default: break;
			}
		}
	}
}

void HistoryInner::toggleFavoriteReaction(not_null<Element*> view) const {
	const auto item = view->data();
	const auto favorite = session().data().reactions().favoriteId();
	if (Window::ShowReactPremiumError(_controller, item, favorite)
		|| !ranges::contains(
			Data::LookupPossibleReactions(item).recent,
			favorite,
			&Data::Reaction::id)) {
		return;
	} else if (!ranges::contains(item->chosenReactions(), favorite)) {
		if (const auto top = itemTop(view); top >= 0) {
			view->animateReaction({ .id = favorite });
		}
	}
	item->toggleReaction(favorite, HistoryReactionSource::Quick);
}

HistoryView::SelectedQuote HistoryInner::selectedQuote(
		not_null<HistoryItem*> item) const {
	if (!hasSelectedText() || _selectedTextItem != item) {
		return {};
	}
	const auto view = item->mainView();
	if (!view) {
		return {};
	}
	return view->selectedReplyQuote(_selectedTextSelection);
}

void HistoryInner::contextMenuEvent(QContextMenuEvent *e) {
	if (e->reason() == QContextMenuEvent::Mouse) {
		mouseActionUpdate(e->globalPos());
	}
	if (_widgetTouch->mouseMenu(e)) {
		e->accept();
		return;
	}
	showContextMenu(e);
	_widgetSelection->watch(_menu.get());
}

void HistoryInner::showContextMenu(QContextMenuEvent *e, bool showFromTouch) {
	if (e->reason() == QContextMenuEvent::Mouse) {
		mouseActionUpdate(e->globalPos());
	} else if (e->reason() == QContextMenuEvent::Keyboard) {
		if (_accessibilityFocusedItem) {
			_dragStateItem = _accessibilityFocusedItem;
		}
	}

	const auto link = ClickHandler::getActive();
	if (_controller->showFrozenError()) {
		return;
	} else if (link
		&& !link->property(
			kSendReactionEmojiProperty).value<Data::ReactionId>().empty()
		&& _reactionsManager->showContextMenu(
			this,
			e,
			session().data().reactions().favoriteId())) {
		return;
	} else if (link && link->property(kFastShareProperty).value<bool>()) {
		if (const auto item = _dragStateItem) {
			const auto view = viewByItem(item);
			const auto rightSize = view->rightActionSize().value_or(QSize());
			const auto parameters = view->reactionButtonParameters({}, {});
			const auto reactionsSkip = view->embedReactionsInBubble()
				? 0
				: parameters.reactionsHeight;
			const auto top = itemTop(view)
				+ view->height()
				- reactionsSkip
				- parameters.keyboardHeight
				- _visibleAreaTop
				- rightSize.height();
			const auto right = rect::right(view->innerGeometry())
				- st::historyFastShareLeft
				- rightSize.width();
			HistoryView::ShowTopPeersSelector(
				this,
				_controller->uiShow(),
				item->fullId(),
				parentWidget()->mapToGlobal(QPoint(right, top)));
			return;
		}
	}
	auto selectedState = getSelectionState();

	// -2 - has full selected items, but not over, -1 - has selection, but no over, 0 - no selection, 1 - over text, 2 - over full selected items
	auto isUponSelected = 0;
	auto hasSelected = 0;
	if (hasSelectedItems()) {
		hasSelected = 2;
		if (_dragStateItem && _selected.contains(_dragStateItem)) {
			isUponSelected = 2;
		} else {
			isUponSelected = -2;
		}
	} else if (hasSelectedText()) {
		isUponSelected = -1;
		hasSelected = _selectedTextSelection.empty() ? 0 : 1;
		if (Element::Moused()
			&& Element::Moused() == Element::Hovered()
			&& _selectedTextItem == Element::Moused()->data()) {
			auto mousePos = mapPointToItem(mapFromGlobal(_mousePosition), Element::Moused());
			StateRequest request;
			request.flags |= Ui::Text::StateRequest::Flag::LookupSymbol;
			auto dragState = Element::Moused()->textState(mousePos, request);
			if (Element::Moused()->selectionContains(
					_selectedTextSelection,
					dragState)) {
				isUponSelected = 1;
			}
		}
	}
	if (showFromTouch && hasSelected && isUponSelected < hasSelected) {
		isUponSelected = hasSelected;
	}

	const auto groupLeaderOrSelf = [](HistoryItem *item) -> HistoryItem* {
		if (!item) {
			return nullptr;
		} else if (const auto group = item->history()->owner().groups().find(item)) {
			return group->items.front();
		}
		return item;
	};
	const auto leaderOrSelf = groupLeaderOrSelf(_dragStateItem);
	const auto hasWhoReactedItem = leaderOrSelf
		&& Api::WhoReactedExists(leaderOrSelf, Api::WhoReactedList::All);
	using namespace HistoryView::Reactions;
	const auto clickedReaction = ReactionIdOfLink(link);
	const auto linkPhoneNumber = link
		? link->property(kPhoneNumberLinkProperty).toString()
		: QString();
	const auto linkUserpicPeerId = (link && _dragStateUserpic)
		? link->property(kPeerLinkPeerIdProperty).toULongLong()
		: 0;
	const auto todoListTaskId = link
		? link->property(kTodoListItemIdProperty).toInt()
		: 0;
	const auto pollOptionLink = link
		? link->property(kPollOptionProperty).toByteArray()
		: QByteArray();
	const auto session = &this->session();
	_whoReactedMenuLifetime.destroy();
	if (!clickedReaction.empty() && leaderOrSelf) {
		if (clickedReaction.paid()) {
			Payments::ShowPaidReactionDetails(
				_controller,
				leaderOrSelf,
				viewByItem(leaderOrSelf),
				HistoryReactionSource::Selector);
			e->accept();
			return;
		} else if (Api::WhoReactedExists(
				leaderOrSelf,
				Api::WhoReactedList::One)) {
			HistoryView::ShowWhoReactedMenu(
				&_menu,
				e->globalPos(),
				this,
				leaderOrSelf,
				clickedReaction,
				_controller,
				_whoReactedMenuLifetime);
			e->accept();
			return;
		} else if (HistoryView::ShowReactionPreview(
				_controller,
				leaderOrSelf->fullId(),
				clickedReaction)) {
			return;
		}
	}
	if (!linkPhoneNumber.isEmpty()) {
		PhoneClickHandler(session, linkPhoneNumber).onClick(
			prepareClickContext(
				Qt::LeftButton,
				_dragStateItem ? _dragStateItem->fullId() : FullMsgId()));
		return;
	}
	_menu = base::make_unique_q<Ui::PopupMenu>(this, st::popupMenuWithIcons);
	if (linkUserpicPeerId) {
		_widget->fillSenderUserpicMenu(
			_menu.get(),
			session->data().peer(PeerId(linkUserpicPeerId)));
		Window::AddSenderUserpicModerateAction(
			_controller,
			[&] {
				auto moderateItem = _dragStateItem;
				const auto contextY = mapFromGlobal(e->globalPos()).y();
				enumerateItems<EnumItemsDirection::TopToBottom>(
					[&](not_null<Element*> view, int top, int bottom) {
						if (bottom <= contextY) {
							return true;
						} else if (top > contextY) {
							return false;
						}
						const auto item = view->data();
						if (item->from()->id == PeerId(linkUserpicPeerId)) {
							moderateItem = item;
						}
						return false;
					});
				return moderateItem;
			}(),
			Ui::Menu::CreateAddActionCallback(_menu.get()));
		if (_menu->empty()) {
			_menu = nullptr;
		} else {
			_menu->setForcedOrigin(Ui::PanelAnimation::Origin::BottomLeft);
			_menu->popup(e->globalPos());
			e->accept();
		}
		return;
	}
	const auto controller = _controller;
	const auto canViewMessageStats = [&](HistoryItem *item) {
		if (!item
			|| item->isService()
			|| !peerIsChannel(item->fullId().peer)
			|| _peer->isMegagroup()) {
			return false;
		}
		const auto channel = _peer->asChannel();
		if (!channel) {
			return false;
		}
		constexpr auto kMinViewsCount = 10;
		return ((channel->flags() & ChannelDataFlag::CanGetStatistics)
			|| (channel->canPostMessages()
				&& item->viewsCount() >= kMinViewsCount));
	};
	const auto addItemActions = [&](
			HistoryItem *item,
			HistoryItem *albumPartItem) {
		if (!item
			|| !item->isRegular()
			|| IsAnchoredEphemeral(item)
			|| isUponSelected == 2
			|| isUponSelected == -2) {
			return;
		}
		const auto itemId = item->fullId();
		const auto repliesCount = item->repliesCount();
		const auto withReplies = (repliesCount > 0);
		const auto topicRootId = item->history()->isForum()
			? item->topicRootId()
			: 0;
		if (topicRootId
			|| (withReplies && item->history()->peer->isMegagroup())) {
			const auto highlightId = topicRootId ? item->id : 0;
			const auto rootId = topicRootId
				? topicRootId
				: repliesCount
				? item->id
				: item->replyToTop();
			const auto phrase = topicRootId
				? tr::lng_replies_view_topic(tr::now)
				: tr::lng_replies_view(
					tr::now,
					lt_count,
					repliesCount);
			_menu->addAction(phrase, [=] {
				controller->showRepliesForMessage(
					_history,
					rootId,
					highlightId);
			}, &st::menuIconViewReplies);
		}
		const auto t = base::unixtime::now();
		const auto editItem = (albumPartItem && albumPartItem->allowsEdit(t))
			? albumPartItem
			: item->allowsEdit(t)
			? item
			: nullptr;
		if (editItem) {
			const auto editItemId = editItem->fullId();
			_menu->addAction(tr::lng_context_edit_msg(tr::now), [=] {
				if (const auto item = session->data().message(editItemId)) {
					const auto selection = getSelectedTextRange(item);
					if (!selection.empty()) {
						clearSelected(true);
					}
					if (item->richPage()
						|| Iv::Editor::HasEditWindowFor(
							session,
							editItemId)) {
						Ui::PreventDelayedActivation();
					}
					_widget->editMessage(item, selection);
				}
			}, &st::menuIconEdit);
		}
		if (session->factchecks().canEdit(item)) {
			const auto text = item->factcheckText();
			const auto phrase = text.empty()
				? tr::lng_context_add_factcheck(tr::now)
				: tr::lng_context_edit_factcheck(tr::now);
			_menu->addAction(phrase, [=] {
				const auto limit = session->factchecks().lengthLimit();
				controller->show(Box(EditFactcheckBox, text, limit, [=](
						TextWithEntities result) {
					const auto show = controller->uiShow();
					session->factchecks().save(itemId, text, result, show);
				}, FactcheckFieldIniter(controller->uiShow())));
			}, &st::menuIconFactcheck);
		}
		const auto pinItem = (item->canPin() && item->isPinned())
			? item
			: groupLeaderOrSelf(item);
		if (pinItem->canPin()) {
			const auto isPinned = pinItem->isPinned();
			const auto pinItemId = pinItem->fullId();
			_menu->addAction(isPinned ? tr::lng_context_unpin_msg(tr::now) : tr::lng_context_pin_msg(tr::now), crl::guard(controller, [=] {
				Window::ToggleMessagePinned(controller, pinItemId, !isPinned);
			}), isPinned ? &st::menuIconUnpin : &st::menuIconPin);
		}
		if (canViewMessageStats(item)) {
			const auto channel = _peer->asChannel();
			auto callback = crl::guard(controller, [=] {
				controller->showSection(
					Info::Statistics::Make(channel, itemId, {}));
			});
			_menu->addAction(
				tr::lng_stats_title(tr::now),
				std::move(callback),
				&st::menuIconStats);
		}
	};
	const auto addPhotoActions = [&](not_null<PhotoData*> photo, HistoryItem *item) {
		const auto media = photo->activeMediaView();
		const auto itemId = item ? item->fullId() : FullMsgId();
		if (!photo->isNull() && media && media->loaded() && !hasCopyMediaRestriction(item)) {
			_menu->addAction(tr::lng_context_save_image(tr::now), base::fn_delayed(st::defaultDropdownMenu.menu.ripple.hideDuration, this, [=] {
				savePhotoToFile(photo);
			}), &st::menuIconSaveImage);
			_menu->addAction(tr::lng_context_copy_image(tr::now), [=] {
				copyContextImage(photo, itemId);
			}, &st::menuIconCopy);
		}
		if (photo->hasAttachedStickers()) {
			_menu->addAction(tr::lng_context_attached_stickers(tr::now), [=] {
				session->api().attachedStickers().requestAttachedStickerSets(
					controller,
					photo);
			}, &st::menuIconStickers);
		}
	};
	auto rateTranscriptionItem = (HistoryItem*)(nullptr);
	const auto addDocumentActions = [&](not_null<DocumentData*> document, HistoryItem *item) {
		if (document->loading()) {
			_menu->addAction(tr::lng_context_cancel_download(tr::now), [=] {
				cancelContextDownload(document);
			}, &st::menuIconCancel);
			return;
		}
		const auto itemId = item ? item->fullId() : FullMsgId();
		if (document->isGifv()) {
			const auto notAutoplayedGif = [&] {
				return item
					&& !Data::AutoDownload::ShouldAutoPlay(
						session->settings().autoDownload(),
						item->history()->peer,
						document);
			}();
			if (notAutoplayedGif) {
				_menu->addAction(tr::lng_context_open_gif(tr::now), [=] {
					openContextGif(itemId);
				}, &st::menuIconShowInChat);
			}
			if (!hasCopyMediaRestriction(item)) {
				_menu->addAction(tr::lng_context_save_gif(tr::now), [=] {
					saveContextGif(itemId);
				}, &st::menuIconGif);
			}
		}
		if (!document->filepath(true).isEmpty()) {
			_menu->addAction(Platform::IsMac() ? tr::lng_context_show_in_finder(tr::now) : tr::lng_context_show_in_folder(tr::now), [=] {
				showContextInFolder(document);
			}, &st::menuIconShowInFolder);
		}
		if (item
			&& !hasCopyMediaRestriction(item)
			&& !HistoryView::ItemHasTtl(item)) {
			HistoryView::AddSaveSoundForNotifications(
				_menu,
				item,
				document,
				controller);
			HistoryView::AddSaveDocumentAction(
				Ui::Menu::CreateAddActionCallback(_menu),
				item,
				document,
				controller);
			HistoryView::AddCopyFilename(
				_menu,
				document,
				[=] { return showCopyRestrictionForSelected(); });
		}
		if (document->hasAttachedStickers()) {
			_menu->addAction(tr::lng_context_attached_stickers(tr::now), [=] {
				session->api().attachedStickers().requestAttachedStickerSets(
					controller,
					document);
			}, &st::menuIconStickers);
		}
		if (item
			&& (document->isVoiceMessage() || document->isVideoMessage())
			&& Menu::HasRateTranscribeItem(item)) {
			rateTranscriptionItem = item;
		}
	};

#ifdef _DEBUG // Sometimes we need to save emoji to files.
	if (const auto item = _dragStateItem) {
		const auto emojiStickers = &session->emojiStickersPack();
		if (const auto view = item->media() ? nullptr : item->mainView()) {
			if (const auto isolated = view->isolatedEmoji()) {
				if (const auto sticker = emojiStickers->stickerForEmoji(
						isolated)) {
					addDocumentActions(sticker.document, item);
				} else if (v::is<QString>(isolated.items.front())
					&& v::is_null(isolated.items[1])) {
					const auto id = v::get<QString>(isolated.items.front());
					const auto docId = id.toULongLong();
					const auto document = session->data().document(docId);
					if (document->sticker()) {
						addDocumentActions(document, item);
					}
				}
			}
		}
	}
#endif

	const auto asGroup = !Element::Moused()
		|| (Element::Moused() != Element::Hovered())
		|| (Element::Moused()->pointState(
			mapPointToItem(
				mapFromGlobal(_mousePosition),
				Element::Moused())
		) != HistoryView::PointState::GroupPart);
	const auto addSelectMessageAction = [&](not_null<HistoryItem*> item) {
		if (item->canBeSelected() && !hasSelectRestriction()) {
			const auto itemId = item->fullId();
			_menu->addAction(tr::lng_context_select_msg(tr::now), [=] {
				if (const auto item = session->data().message(itemId)) {
					if ([[maybe_unused]] const auto view = viewByItem(item)) {
						clearTextSelection();
						if (asGroup) {
							changeSelectionAsGroup(
								&_selected,
								item,
								SelectAction::Select);
						} else {
							changeSelection(&_selected, item, SelectAction::Select);
						}
						_accessibilitySelectionAnchor = nullptr;
						repaintItem(item);
						_widget->updateTopBarSelection();
					}
				}
			}, &st::menuIconSelect);
			const auto collectBetween = [=](
					not_null<HistoryItem*> from,
					not_null<HistoryItem*> to,
					int max) -> HistoryItemsList {
				auto current = from;
				auto collected = HistoryItemsList();
				collected.reserve(max);
				collected.push_back(from);
				collected.push_back(to);
				const auto toId = to->fullId();
				while (true) {
					if (collected.size() > max) {
						return {};
					}
					const auto view = viewByItem(current);
					const auto nextView = nextItem(view);
					if (!nextView) {
						return {};
					}
					const auto nextItem = nextView->data();
					if (nextItem->fullId() == toId) {
						return collected;
					}
					if (nextItem->canBeSelected()) {
						collected.push_back(nextItem);
					}
					current = nextItem;
				}
			};

			[&] { // Select up to this message.
				if (selectedState.count <= 0) {
					return;
				}
				const auto toItem = groupLeaderOrSelf(item);
				auto topToBottom = false;
				auto nearestItem = (HistoryItem*)(nullptr);
				{
					auto minDiff = std::numeric_limits<int>::max();
					for (const auto &item : _selected) {
						const auto diff = item->fullId().msg.bare
							- toItem->fullId().msg.bare;
						if (std::abs(diff) < minDiff) {
							nearestItem = item;
							minDiff = std::abs(diff);
							topToBottom = (diff < 0);
						}
					}
				}
				if (!nearestItem) {
					return;
				}
				const auto start = (topToBottom ? nearestItem : toItem);
				const auto end = (topToBottom ? toItem : nearestItem);
				const auto left = MaxSelectedItems
					- selectedState.count
					+ (topToBottom ? 0 : 1);
				if (collectBetween(start, end, left).empty()) {
					return;
				}
				const auto startId = start->fullId();
				const auto endId = end->fullId();
				const auto callback = [=] {
					const auto from = session->data().message(startId);
					const auto to = session->data().message(endId);
					if (from && to) {
						for (const auto &i : collectBetween(from, to, left)) {
							changeSelectionAsGroup(
								&_selected,
								i,
								SelectAction::Select);
						}
						_accessibilitySelectionAnchor = nullptr;
						update();
						_widget->updateTopBarSelection();
					}
				};
				_menu->addAction(
					tr::lng_context_select_msg_bulk(tr::now),
					callback,
					&st::menuIconSelect);
			}();
		}
	};

	const auto addReplyAction = [&](HistoryItem *item) {
		if (!item
			|| (!item->isRegular() && !CanReplyToEphemeral(item))
			|| IsAnchoredEphemeral(item)) {
			return;
		}
		const auto canSendReply = CanSendReply(item);
		const auto canReply = canSendReply || item->allowsForward();
		if (canReply) {
			const auto selected = selectedQuote(item);
			auto text = (selected
				? tr::lng_context_quote_and_reply
				: todoListTaskId
				? tr::lng_context_reply_to_task
				: tr::lng_context_reply_msg)(
					tr::now,
					Ui::Text::FixAmpersandInAction);
			const auto replyToItem = selected.item ? selected.item : item;
			const auto itemId = replyToItem->fullId();
			_menu->addAction(std::move(text), [=] {
				_widget->replyToMessage({
					.messageId = itemId,
					.quote = selected.highlight.quote,
					.quoteOffset = selected.highlight.quoteOffset,
					.todoItemId = todoListTaskId,
					.richQuote = selected.highlight.richQuote,
				});
				if (selected) {
					_widget->clearSelected();
				}
			}, &st::menuIconReply);
			const auto media = item->media();
			const auto document = media
				? media->document()
				: nullptr;
			if (canSendReply && document && document->isVoiceMessage()) {
				const auto msgId = item->fullId();
				if (const auto t = HistoryView::CurrentVoiceTimecode(msgId)) {
					Menu::AddTimecodeAction(
						_menu.get(),
						*t,
						HistoryView::VoiceTimecodeUpdates(msgId),
						[=] {
							const auto cur
								= HistoryView::CurrentVoiceTimecode(msgId);
							_widget->replyToMessage({ .messageId = msgId });
							_widget->insertTextAtCursor(cur.value_or(*t));
						});
				}
			}
		}
	};

	const auto addPinSelectedActions = [&] {
		const auto selected = getSelectedItems();
		AddPinSelectedMessagesAction(
			_menu.get(),
			controller,
			selected,
			crl::guard(this, [=] { _widget->clearSelected(); }));
		auto ids = Window::MessagesToUnpin(session, selected);
		if (ids.empty()) {
			return;
		}
		_menu->addAction(
			tr::lng_context_unpin_selected(tr::now),
			crl::guard(this, [=] {
				Window::UnpinMessages(controller, ids, crl::guard(this, [=] {
					_widget->clearSelected();
				}));
			}),
			&st::menuIconUnpin);
	};

	const auto addTodoListAction = [&](HistoryItem *item) {
		if (!item || !Window::PeerMenuShowAddTodoListTasks(item)) {
			return;
		}
		const auto itemId = item->fullId();
		_menu->addAction(
			tr::lng_todo_add_title(tr::now),
			crl::guard(this, [=] {
				if (const auto item = session->data().message(itemId)) {
					Window::PeerMenuAddTodoListTasks(_controller, item);
				}
			}),
			&st::menuIconAdd);
	};
	const auto lnkPhoto = link
		? reinterpret_cast<PhotoData*>(
			link->property(kPhotoLinkMediaProperty).toULongLong())
		: nullptr;
	const auto lnkDocument = link
		? reinterpret_cast<DocumentData*>(
			link->property(kDocumentLinkMediaProperty).toULongLong())
		: nullptr;
	if (lnkPhoto || lnkDocument) {
		const auto item = _dragStateItem;
		const auto itemId = item ? item->fullId() : FullMsgId();
		addReplyAction(item);

		if (isUponSelected > 0) {
			const auto selectedText = getSelectedText();
			if (!hasCopyRestrictionForSelected()
				&& !selectedText.empty()) {
				_menu->addAction(
					(isUponSelected > 1
						? tr::lng_context_copy_selected_items(tr::now)
						: tr::lng_context_copy_selected(tr::now)),
					[=] {
						copySelectedText();
						if (hasSelectedItems()) {
							clearSelected();
						}
					},
					&st::menuIconCopy);
			}
			if (item && !Ui::SkipTranslate(selectedText.rich)) {
				const auto peer = item->history()->peer;
				_menu->addAction(tr::lng_context_translate_selected({}), [=] {
					_controller->show(Box(
						Ui::TranslateBox,
						peer,
						MsgId(),
						getSelectedText().rich,
						hasCopyRestrictionForSelected()));
				}, &st::menuIconTranslate);
			}
		}
		addItemActions(item, item);
		if (!selectedState.count) {
			if (lnkPhoto) {
				addPhotoActions(lnkPhoto, item);
			} else {
				addDocumentActions(lnkDocument, item);
			}
		}
		if (item
			&& item->hasDirectLink()
			&& isUponSelected != 2
			&& isUponSelected != -2
			&& !IsAnchoredEphemeral(item)) {
			_menu->addAction(item->history()->peer->isMegagroup() ? tr::lng_context_copy_message_link(tr::now) : tr::lng_context_copy_post_link(tr::now), [=] {
				HistoryView::CopyPostLink(controller, itemId, HistoryView::Context::History);
			}, &st::menuIconLink);
		}
		if (isUponSelected > 1) {
			if (selectedState.count > 0 && selectedState.canForwardCount == selectedState.count) {
				_menu->addAction(tr::lng_context_forward_selected(tr::now), [=] {
					_widget->forwardSelected();
				}, &st::menuIconForward);
			}
			if (selectedState.count > 0 && selectedState.canDeleteCount == selectedState.count) {
				_menu->addAction(tr::lng_context_delete_selected(tr::now), [=] {
					_widget->confirmDeleteSelected();
				}, &st::menuIconDelete);
			}
			addPinSelectedActions();
			if (selectedState.count > 0 && !hasCopyRestrictionForSelected()) {
				Menu::AddDownloadFilesAction(
					_menu,
					controller,
					selectedItemsForExport(),
					this);
				Iv::AddSaveRichMessageHtmlAction(
					_menu,
					controller,
					selectedItemsForExport(),
					this);
			}
			_menu->addAction(tr::lng_context_clear_selection(tr::now), [=] {
				_widget->clearSelected();
			}, &st::menuIconSelect);
		} else if (item) {
			const auto itemId = item->fullId();
			const auto blockSender = item->history()->peer->isRepliesChat();
			if (isUponSelected != -2) {
				if (item->allowsForward() && !IsAnchoredEphemeral(item)) {
					_menu->addAction(tr::lng_context_forward_msg(tr::now), [=] {
						forwardItem(itemId);
					}, &st::menuIconForward);
				}
				if (HistoryView::CanAddOfferToMessage(item)) {
					_menu->addAction(tr::lng_context_add_offer(tr::now), [=] {
						Api::AddOfferToMessage(_controller->uiShow(), itemId);
					}, &st::menuIconTagSell);
				}
				if (item->canDelete()) {
					const auto callback = [=] { deleteItem(itemId); };
					if (item->isUploading()) {
						if (item->media()
							&& item->media()->allowsEditCaption()) {
							_menu->addAction(
								tr::lng_context_upload_edit_caption(tr::now),
								[=] { editCaptionUploadLayer(item); },
								&st::menuIconEdit);
						}
						_menu->addAction(tr::lng_context_cancel_upload(tr::now), callback, &st::menuIconCancel);
					} else {
						_menu->addAction(Ui::DeleteMessageContextAction(
							_menu->menu(),
							callback,
							item->ttlDestroyAt(),
							[=] { _menu = nullptr; }));
					}
				}
				if (!blockSender && item->suggestReport()) {
					_menu->addAction(tr::lng_context_report_msg(tr::now), [=] {
						reportItem(itemId);
					}, &st::menuIconReport);
				}
				HistoryView::AddEphemeralMessageActions(
					_menu,
					_controller->uiShow(),
					item);
			}
			addSelectMessageAction(item);
			if (isUponSelected != -2) {
				HistoryView::AddEphemeralAboutAction(_menu, item);
			}
			if (isUponSelected != -2 && blockSender) {
				_menu->addAction(tr::lng_profile_block_user(tr::now), [=] {
					blockSenderItem(itemId);
				}, &st::menuIconBlock);
			}
		}
	} else { // maybe cursor on some text history item?
		const auto albumPartItem = _dragStateItem;
		const auto item = [&]() -> HistoryItem* {
			if (e->reason() == QContextMenuEvent::Keyboard
				&& _dragStateItem) {
				return groupLeaderOrSelf(_dragStateItem);
			}
			const auto result = Element::Hovered()
				? Element::Hovered()->data().get()
				: Element::HoveredLink()
				? Element::HoveredLink()->data().get()
				: nullptr;
			return result ? groupLeaderOrSelf(result) : nullptr;
		}();
		const auto partItemOrLeader = (asGroup || !albumPartItem)
			? item
			: albumPartItem;
		const auto itemId = item ? item->fullId() : FullMsgId();
		const auto canDelete = item
			&& item->canDelete()
			&& (item->isRegular() || !item->isService());
		const auto canForward = item
			&& item->allowsForward()
			&& !IsAnchoredEphemeral(item);
		const auto canReport = item && item->suggestReport();
		const auto canBlockSender = item && item->history()->peer->isRepliesChat();
		const auto view = viewByItem(item);
		const auto actionText = link
			? link->copyToClipboardContextItemText()
			: QString();

		const auto sponsored = (item && item->isSponsored())
			? item
			: (Element::Moused() && Element::Moused()->data()->isSponsored())
			? Element::Moused()->data().get()
			: nullptr;
		if (sponsored) {
			Menu::FillSponsored(
				Ui::Menu::CreateAddActionCallback(_menu),
				controller->uiShow(),
				sponsored->fullId());
		}
		if (isUponSelected > 0) {
			addReplyAction(item);
				const auto selectedText = getSelectedText();
			if (!hasCopyRestrictionForSelected() && !selectedText.empty()) {
				_menu->addAction(
					((isUponSelected > 1)
						? tr::lng_context_copy_selected_items(tr::now)
						: tr::lng_context_copy_selected(tr::now)),
					[=] {
						copySelectedText();
						if (hasSelectedItems()) {
							clearSelected();
						}
					},
					&st::menuIconCopy);
			}
			if (item && !Ui::SkipTranslate(selectedText.rich)) {
				const auto peer = item->history()->peer;
				_menu->addAction(tr::lng_context_translate_selected({}), [=] {
					_controller->show(Box(
						Ui::TranslateBox,
						peer,
						MsgId(),
						selectedText.rich,
						hasCopyRestrictionForSelected()));
				}, &st::menuIconTranslate);
			}
			const auto editItem = [&]() -> HistoryItem* {
				const auto view = (item && item->groupId())
					? viewByItem(item)
					: nullptr;
				if (!view) {
					return item;
				} else if (const auto part = view->selectedQuote(
						_selectedTextSelection).item) {
					return part;
				} else if (const auto textItem = view->textItem()) {
					return textItem;
				}
				return item;
			}();
			addItemActions(item, editItem);
		} else {
			addReplyAction(partItemOrLeader);
			Tgw::ListSelection::FillMenu(this, item);
			addTodoListAction(partItemOrLeader);
			addItemActions(item, albumPartItem);
			if (item && !isUponSelected) {
				const auto media = (view ? view->media() : nullptr);
				const auto mediaHasTextForCopy = media && media->hasTextForCopy();
				if (const auto document = media ? media->getDocument() : nullptr) {
					if (!view->isIsolatedEmoji() && document->sticker()) {
						const auto sending = item->isSending();
						if (document->sticker()->set) {
							_menu->addAction(document->isStickerSetInstalled() ? tr::lng_context_pack_info(tr::now) : tr::lng_context_pack_add(tr::now), [=] {
								showStickerPackInfo(document);
							}, &st::menuIconStickers);
						} else if (!sending) {
							Api::AddAddToOwnedSetAction(
								Ui::Menu::CreateAddActionCallback(_menu),
								_controller->uiShow(),
								document);
						}
						if (!sending) {
							const auto isFaved = session->data().stickers().isFaved(document);
							_menu->addAction(isFaved ? tr::lng_faved_stickers_remove(tr::now) : tr::lng_faved_stickers_add(tr::now), [=] {
								Api::ToggleFavedSticker(controller->uiShow(), document, itemId);
							}, isFaved ? &st::menuIconUnfave : &st::menuIconFave);
						}
						if (!hasCopyMediaRestriction(item)) {
							_menu->addAction(tr::lng_context_save_image(tr::now), base::fn_delayed(st::defaultDropdownMenu.menu.ripple.hideDuration, this, [=] {
								saveDocumentToFile(itemId, document);
							}), &st::menuIconDownload);
						}
					}
				}
				if (const auto media = item->media()) {
					if (const auto poll = media->poll()) {
						HistoryView::AddPollActions(
							_menu,
							poll,
							item,
							HistoryView::Context::History,
							_controller,
							!pollOptionLink.isEmpty(),
							canViewMessageStats(item));
					} else if (const auto contact = media->sharedContact()) {
						const auto phone = contact->phoneNumber;
						_menu->addAction(tr::lng_profile_copy_phone(tr::now), [=] {
							QGuiApplication::clipboard()->setText(phone);
						}, &st::menuIconCopy);
					} else if (media->gift()) {
						HistoryView::AddGiftMessageAction(
							_menu,
							item,
							controller);
					} else if (!rateTranscriptionItem && media->document()) {
						if ((media->document()->isVoiceMessage()
								|| media->document()->isVideoMessage())
							&& Menu::HasRateTranscribeItem(item)) {
							rateTranscriptionItem = item;
						}
					}
				}
				if (item->isRegular()
					&& item->Has<HistoryServiceGramTransfer>()) {
					if (const auto user = item->history()->peer->asUser()) {
						Window::AddSendMoneyAction(
							controller,
							user,
							Ui::Menu::CreateAddActionCallback(_menu));
					}
				}
				if (!item->isService() && view && actionText.isEmpty()) {
					const auto hasRestriction = hasCopyRestriction(item);
					if (!hasRestriction
						&& (view->hasVisibleText() || mediaHasTextForCopy)) {
						_menu->addAction(
							tr::lng_context_copy_text(tr::now),
							[=] { copyContextText(itemId); },
							&st::menuIconCopy);
					}
					if ((!item->translation() || !_history->translatedTo())
						&& (view->hasVisibleText() || mediaHasTextForCopy)) {
						const auto peer = item->history()->peer;
						const auto itemId = item->id;
						const auto translate = mediaHasTextForCopy
							? (HistoryView::TransribedText(item)
								.append('\n')
								.append(item->originalText()))
							: item->originalText();
						if (!translate.text.isEmpty()
							&& !Ui::SkipTranslate(translate)) {
							_menu->addAction(tr::lng_context_translate(tr::now), [=] {
								_controller->show(Box(
									Ui::TranslateBox,
									peer,
									mediaHasTextForCopy ? MsgId() : itemId,
									translate,
									hasRestriction));
							}, &st::menuIconTranslate);
						}
					}
				}
				if (view) {
					Tgw::AddLogAction(_menu, view, controller->uiShow());
				}
			}
		}
		if (!actionText.isEmpty()) {
			_menu->addAction(
				actionText,
				[text = link->copyToClipboardText()] {
					QGuiApplication::clipboard()->setText(text);
				},
				&st::menuIconCopy);
		} else if (item
			&& item->hasDirectLink()
			&& isUponSelected != 2
			&& isUponSelected != -2
			&& !IsAnchoredEphemeral(item)) {
			_menu->addAction(item->history()->peer->isMegagroup() ? tr::lng_context_copy_message_link(tr::now) : tr::lng_context_copy_post_link(tr::now), [=] {
				HistoryView::CopyPostLink(controller, itemId, HistoryView::Context::History);
			}, &st::menuIconLink);
		}
		if (sponsored) {
			const auto about = tr::lng_sponsored_menu_revenued_about(tr::now);
			const auto hasAbout = ranges::contains(
				_menu->items(),
				about,
				&Ui::Menu::ItemBase::text);
			if (!hasAbout) {
				if (!_menu->empty()) {
					_menu->addSeparator(&st::expandedMenuSeparator);
				}
				auto item = base::make_unique_q<Ui::Menu::MultilineAction>(
					_menu->menu(),
					st::menuWithIcons,
					st::historyHasCustomEmoji,
					st::historySponsoredAboutMenuLabelPosition,
					TextWithEntities{ tr::lng_sponsored_title(tr::now) },
					&st::menuIconInfo);
				item->clicks(
				) | rpl::on_next([=] {
					controller->show(Box(Ui::AboutSponsoredBox));
				}, item->lifetime());
				_menu->addAction(std::move(item));
			}
		}
		if (isUponSelected > 1) {
			if (selectedState.count > 0 && selectedState.count == selectedState.canForwardCount) {
				_menu->addAction(tr::lng_context_forward_selected(tr::now), [=] {
					_widget->forwardSelected();
				}, &st::menuIconForward);
			}
			if (selectedState.count > 0 && selectedState.count == selectedState.canDeleteCount) {
				_menu->addAction(tr::lng_context_delete_selected(tr::now), [=] {
					_widget->confirmDeleteSelected();
				}, &st::menuIconDelete);
			}
			addPinSelectedActions();
			if (selectedState.count > 0 && !hasCopyRestrictionForSelected()) {
				Menu::AddDownloadFilesAction(
					_menu,
					controller,
					selectedItemsForExport(),
					this);
				Iv::AddSaveRichMessageHtmlAction(
					_menu,
					controller,
					selectedItemsForExport(),
					this);
			}
			_menu->addAction(tr::lng_context_clear_selection(tr::now), [=] {
				_widget->clearSelected();
			}, &st::menuIconSelect);
		} else if (item
			&& ((isUponSelected != -2 && (canForward || canDelete))
				|| item->isRegular()
				|| item->isEphemeral())) {
			if (isUponSelected != -2) {
				if (canForward) {
					_menu->addAction(tr::lng_context_forward_msg(tr::now), [=] {
						forwardAsGroup(itemId);
					}, &st::menuIconForward);
				}
				if (HistoryView::CanAddOfferToMessage(item)) {
					_menu->addAction(tr::lng_context_add_offer(tr::now), [=] {
						Api::AddOfferToMessage(_controller->uiShow(), itemId);
					}, &st::menuIconTagSell);
				}
				if (canDelete) {
					const auto callback = [=] {
						deleteAsGroup(itemId);
					};
					if (item->isUploading()) {
						if (item->media()
							&& item->media()->allowsEditCaption()) {
							_menu->addAction(
								tr::lng_context_upload_edit_caption(tr::now),
								[=] { editCaptionUploadLayer(item); },
								&st::menuIconEdit);
						}
						_menu->addAction(tr::lng_context_cancel_upload(tr::now), callback, &st::menuIconCancel);
					} else {
						_menu->addAction(Ui::DeleteMessageContextAction(
							_menu->menu(),
							callback,
							item->ttlDestroyAt(),
							[=] { _menu = nullptr; }));
					}
				}
				if (!canBlockSender && canReport) {
					_menu->addAction(tr::lng_context_report_msg(tr::now), [=] {
						reportAsGroup(itemId);
					}, &st::menuIconReport);
				}
				HistoryView::AddEphemeralMessageActions(
					_menu,
					_controller->uiShow(),
					item);
			}
			addSelectMessageAction(partItemOrLeader);
			if (isUponSelected != -2) {
				HistoryView::AddEphemeralAboutAction(_menu, item);
			}
			if (isUponSelected != -2 && canBlockSender) {
				_menu->addAction(tr::lng_profile_block_user(tr::now), [=] {
					blockSenderAsGroup(itemId);
				}, &st::menuIconBlock);
			}
		} else if (Element::Moused()) {
			addSelectMessageAction(Element::Moused()->data());
		}
	}

	if (_dragStateItem) {
		const auto view = viewByItem(_dragStateItem);
		const auto textItem = view ? view->textItem() : _dragStateItem;
		const auto wasAmount = _menu->items().size();
		HistoryView::AddEmojiPacksAction(
			_menu,
			textItem ? textItem : _dragStateItem,
			HistoryView::EmojiPacksSource::Message,
			_controller);
		const auto added = (_menu->items().size() > wasAmount);
		HistoryView::AddSelectRestrictionAction(
			_menu,
			textItem ? textItem : _dragStateItem,
			!added);
	}
	if (hasWhoReactedItem) {
		HistoryView::AddWhoReactedAction(
			_menu,
			this,
			leaderOrSelf,
			_controller);
	} else if (leaderOrSelf) {
		HistoryView::MaybeAddWhenEditedForwardedAction(
			_menu,
			leaderOrSelf,
			_controller);
	}

	if (!_menu->empty() && rateTranscriptionItem) {
		_menu->insertAction(0, base::make_unique_q<Menu::RateTranscribe>(
			_menu,
			_menu->st().menu,
			Menu::RateTranscribeCallbackFactory(rateTranscriptionItem)));
	}

	if (!pollOptionLink.isEmpty() && leaderOrSelf && !_menu->empty()) {
		const auto pollItemId = leaderOrSelf->fullId();
		_menu->stashContent([=](not_null<Ui::PopupMenu*> menu) {
			HistoryView::FillPollOptionPage(
				menu,
				&session->data(),
				pollItemId,
				pollOptionLink,
				_controller,
				[=] {
					_widget->replyToMessage({
						.messageId = pollItemId,
						.pollOption = pollOptionLink,
					});
				});
		});
	}

	if (leaderOrSelf && !_menu->empty()) {
		const auto media = leaderOrSelf->media();
		const auto poll = media ? media->poll() : nullptr;
		if (poll && !poll->closed()) {
			if (poll->hideResultsUntilClose()) {
				HistoryView::InsertPollHiddenResultsLabel(_menu.get());
			}
			HistoryView::InsertPollVoteRestrictionsLabel(
				_menu.get(),
				leaderOrSelf,
				poll);
		}
	}

	if (_menu->empty()) {
		_menu = nullptr;
		return;
	}
	using namespace HistoryView::Reactions;
	const auto desiredPosition = e->globalPos();
	const auto reactItem = Element::Hovered()
		? Element::Hovered()->data().get()
		: nullptr;
	const auto attached = reactItem
		? AttachSelectorToMenu(
			_menu.get(),
			controller,
			desiredPosition,
			reactItem,
			[=](ChosenReaction reaction) { reactionChosen(reaction); },
			ItemReactionsAbout(reactItem))
		: AttachSelectorResult::Skipped;
	if (attached == AttachSelectorResult::Failed) {
		_menu = nullptr;
		return;
	}
	HistoryView::AttachPollOptionTabs(_menu.get(), desiredPosition);
	if (attached == AttachSelectorResult::Attached) {
		_menu->popupPrepared();
	} else {
		_menu->popup(desiredPosition);
	}
	e->accept();
}

bool HistoryInner::hasCopyRestriction(HistoryItem *item) const {
	return !_peer->allowsForwarding() || (item && item->forbidsForward());
}

bool HistoryInner::hasCopyMediaRestriction(
		not_null<HistoryItem*> item) const {
	return hasCopyRestriction(item) || item->forbidsSaving();
}

bool HistoryInner::showCopyRestriction(HistoryItem *item) {
	if (!hasCopyRestriction(item)) {
		return false;
	}
	_controller->showToast(_peer->isBroadcast()
		? tr::lng_error_nocopy_channel(tr::now)
		: _peer->isUser()
		? tr::lng_error_nocopy_user(tr::now)
		: tr::lng_error_nocopy_group(tr::now));
	return true;
}

bool HistoryInner::showCopyMediaRestriction(not_null<HistoryItem*> item) {
	if (!hasCopyMediaRestriction(item)) {
		return false;
	}
	_controller->showToast(_peer->isBroadcast()
		? tr::lng_error_nocopy_channel(tr::now)
		: _peer->isUser()
		? tr::lng_error_nocopy_user(tr::now)
		: tr::lng_error_nocopy_group(tr::now));
	return true;
}

bool HistoryInner::hasCopyRestrictionForSelected() const {
	if (hasCopyRestriction()) {
		return true;
	}
	for (const auto &item : _selected) {
		if (item && item->forbidsForward()) {
			return true;
		}
	}
	const auto textItem = hasSelectedText()
		? _selectedTextItem
		: _widgetSelection->item();
	return textItem && textItem->forbidsForward();
}

bool HistoryInner::showCopyRestrictionForSelected() {
	for (const auto &item : _selected) {
		if (showCopyRestriction(item)) {
			return true;
		}
	}
	const auto textItem = hasSelectedText()
		? _selectedTextItem
		: _widgetSelection->item();
	return textItem && showCopyRestriction(textItem);
}

void HistoryInner::copySelectedText(bool withImageText) {
	if (showCopyRestrictionForSelected()) {
		return;
	}
	auto text = getSelectedTextParts();
	if (text.empty() && (!withImageText || text.images.empty())) {
		return;
	}
	HistoryView::CopySelection({
		.show = _controller->uiShow(),
		.session = &session(),
		.text = std::move(text),
		.blocks = getSelectedRichBlocks(),
		.withImageText = withImageText,
	});
}

void HistoryInner::editCaptionUploadLayer(not_null<HistoryItem*> item) {
	if (const auto view = viewByItem(item)) {
		if (item->isUploading()) {
			_controller->uiShow()->show(Box(Ui::EditCaptionBox, view));
		}
	}
}

void HistoryInner::savePhotoToFile(not_null<PhotoData*> photo) {
	const auto media = photo->activeMediaView();
	if (photo->isNull() || !media || !media->loaded()) {
		return;
	}

	auto filter = u"JPEG Image (*.jpg);;"_q + FileDialog::AllFilesFilter();
	FileDialog::GetWritePath(
		this,
		tr::lng_save_photo(tr::now),
		filter,
		filedialogDefaultName(u"photo"_q, u".jpg"_q),
		crl::guard(this, [=](const QString &result) {
			if (!result.isEmpty()) {
				media->saveToFile(result);
			}
		}));
}

void HistoryInner::copyContextImage(
		not_null<PhotoData*> photo,
		FullMsgId itemId) {
	const auto item = session().data().message(itemId);
	const auto media = photo->activeMediaView();
	const auto restricted = item
		? showCopyMediaRestriction(item)
		: IsServerMsgId(itemId.msg);
	if (photo->isNull() || !media || !media->loaded()) {
		return;
	} else if (!restricted) {
		media->setToClipboard();
	}
}

void HistoryInner::showStickerPackInfo(not_null<DocumentData*> document) {
	StickerSetBox::Show(_controller->uiShow(), document);
}

void HistoryInner::cancelContextDownload(not_null<DocumentData*> document) {
	document->cancel();
}

void HistoryInner::showContextInFolder(not_null<DocumentData*> document) {
	const auto filepath = document->filepath(true);
	if (!filepath.isEmpty()) {
		File::ShowInFolder(filepath);
	}
}

void HistoryInner::saveDocumentToFile(
		FullMsgId contextId,
		not_null<DocumentData*> document) {
	DocumentSaveClickHandler::SaveAndTrack(
		contextId,
		document,
		DocumentSaveClickHandler::Mode::ToNewFile);
}

void HistoryInner::openContextGif(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		if (const auto media = item->media()) {
			if (const auto document = media->document()) {
				_controller->openDocument(document, true, { itemId });
			}
		}
	}
}

void HistoryInner::saveContextGif(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		if (!hasCopyMediaRestriction(item)) {
			if (const auto media = item->media()) {
				if (const auto document = media->document()) {
					Api::ToggleSavedGif(
						_controller->uiShow(),
						document,
						item->fullId(),
						true);
				}
			}
		}
	}
}

void HistoryInner::copyContextText(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		if (!showCopyRestriction(item)) {
			if (const auto group = session().data().groups().find(item)) {
				TextUtilities::SetClipboardText(HistoryGroupText(group));
			} else {
				Iv::SetRichBlocksClipboard(
					HistoryItemText(item),
					HistoryItemRichBlocks(item),
					&session());
			}
		}
	}
}

void HistoryInner::resizeEvent(QResizeEvent *e) {
	if (e->oldSize().width() != e->size().width() && _overlayHost) {
		_overlayHost->hide();
	}
	mouseActionUpdate();
}

TextForMimeData HistoryInner::getSelectedText() const {
	return getSelectedTextParts().composed();
}

HistorySelectedTextParts HistoryInner::getSelectedTextParts() const {
	auto selected = _selected;

	if (_mouseAction == MouseAction::Selecting && _dragSelFrom && _dragSelTo) {
		applyDragSelection(&selected);
	}

	if (selected.empty()) {
		if (const auto view = viewByItem(_selectedTextItem)) {
			return { .texts = { view->selectedText(_selectedTextSelection) } };
		} else if (_selectedTextItem) {
			return { .texts = { _selectedText } };
		}
		return { .texts = { _widgetSelection->text() } };
	}

	const auto richContext = (selected.size() > 1);
	auto groups = base::flat_set<not_null<const Data::Group*>>();
	auto texts = base::flat_map<
		Data::MessagePosition,
		HistorySelectedTextEntry>();

	const auto addItem = [&](not_null<HistoryItem*> item) {
		texts.emplace(
			item->position(),
			HistorySelectedTextEntry{
				.item = item,
			});
	};
	const auto addGroup = [&](not_null<const Data::Group*> group) {
		Expects(!group->items.empty());

		const auto item = group->items.back();
		texts.emplace(
			item->position(),
			HistorySelectedTextEntry{
				.item = item,
				.group = group.get(),
			});
	};

	for (const auto &item : selected) {
		if (const auto group = session().data().groups().find(item)) {
			if (groups.contains(group)) {
				continue;
			}
			if (isSelectedGroup(&selected, group)) {
				groups.emplace(group);
				addGroup(group);
			} else {
				addItem(item);
			}
		} else {
			addItem(item);
		}
	}
	auto entries = std::vector<HistorySelectedTextEntry>();
	entries.reserve(texts.size());
	for (const auto &entry : texts) {
		entries.push_back(entry.second);
	}
	return HistorySelectedItemsTextParts(entries, richContext);
}

Iv::RichPageBlocksSlice HistoryInner::getSelectedRichBlocks() const {
	auto selected = _selected;

	if (_mouseAction == MouseAction::Selecting && _dragSelFrom && _dragSelTo) {
		applyDragSelection(&selected);
	}

	if (selected.empty()) {
		const auto view = viewByItem(_selectedTextItem);
		return view
			? view->selectedRichBlocks(_selectedTextSelection)
			: Iv::RichPageBlocksSlice();
	} else if (selected.size() != 1) {
		return {};
	}
	const auto item = selected.front();
	return session().data().groups().find(item)
		? Iv::RichPageBlocksSlice()
		: HistoryItemRichBlocks(item);
}

void HistoryInner::keyPressEvent(QKeyEvent *e) {
	if (_middleClickAutoscroll.active() && e->key() == Qt::Key_Escape) {
		_middleClickAutoscroll.stop();
		return;
	}

	const auto count = accessibilityChildCount();
	if (count > 0 && Ui::ScreenReaderModeActive()) {
		const auto &rows = accessibleRows();
		const auto currentRow = accessibleRowAt(_accessibilityFocusedIndex);
		if (_accessibilityFocusedItem) {
			if (!currentRow
				|| currentRow->kind
					== HistoryView::AccessibleHistoryRow::Kind::UnreadBar
				|| currentRow->kind
					== HistoryView::AccessibleHistoryRow::Kind::DateHeader
				|| currentRow->item.get() != _accessibilityFocusedItem) {
				_accessibilityFocusedIndex = -1;
				_accessibilitySubItemIndex = -1;
				for (auto i = 0, n = int(rows.size()); i < n; ++i) {
					if ((rows[i].kind == HistoryView::AccessibleHistoryRow::Kind::Message
							|| rows[i].kind == HistoryView::AccessibleHistoryRow::Kind::GroupPart)
						&& rows[i].item.get() == _accessibilityFocusedItem) {
						_accessibilityFocusedIndex = i;
						break;
					}
				}
			}
		} else if (_accessibilityFocusedIndex >= 0) {
			if (!currentRow
				|| (currentRow->kind != HistoryView::AccessibleHistoryRow::Kind::UnreadBar
					&& currentRow->kind != HistoryView::AccessibleHistoryRow::Kind::DateHeader)) {
				_accessibilityFocusedIndex = accessibilityUnreadBarIndex();
				_accessibilitySubItemIndex = -1;
			}
		}
		const auto modifiers = e->modifiers()
			& ~(Qt::KeypadModifier | Qt::GroupSwitchModifier);
		if (e->key() == Qt::Key_R && _accessibilityFocusedItem) {
			if (modifiers == Qt::AltModifier) {
				HistoryView::Reactions::ShowAccessibleReactBox(
					_controller,
					_accessibilityFocusedItem);
				e->accept();
				return;
			} else if (modifiers == (Qt::AltModifier | Qt::ShiftModifier)) {
				HistoryView::Reactions::ShowAccessibleWhoReactedBox(
					_controller,
					_accessibilityFocusedItem);
				e->accept();
				return;
			}
		}
		const auto plainKey = (modifiers == Qt::NoModifier);
		if (_accessibilityFocusedIndex >= 0 && _accessibilitySubItemIndex >= 0) {
			const auto &subItems = computeInteractiveSubItems(
				_accessibilityFocusedIndex);
			if (_accessibilitySubItemIndex < int(subItems.size())) {
				if (plainKey
					&& (e->key() == Qt::Key_Return
						|| e->key() == Qt::Key_Enter
						|| e->key() == Qt::Key_Space)) {
					activateInteractiveSubItem(
						_accessibilityFocusedIndex,
						_accessibilitySubItemIndex);
					e->accept();
					return;
				}
				if (plainKey
					&& (e->key() == Qt::Key_Left
						|| e->key() == Qt::Key_Right
						|| e->key() == Qt::Key_Up
						|| e->key() == Qt::Key_Down)) {
					const auto nextSub = HistoryView::FindInlineGridNeighbor(
						subItems,
						_accessibilitySubItemIndex,
						e->key());
					if (nextSub >= 0) {
						setAccessibilitySubItemFocus(
							_accessibilityFocusedIndex,
							nextSub);
						e->accept();
						return;
					}
				}
			}
		}
		const auto shiftRange = (modifiers == Qt::ShiftModifier)
			&& (e->key() == Qt::Key_Up || e->key() == Qt::Key_Down);
		const auto edgeKey = plainKey || (modifiers == Qt::ControlModifier);
		auto newIndex = _accessibilityFocusedIndex;
		auto handledNav = false;
		switch (e->key()) {
		case Qt::Key_Down:
			if (plainKey || shiftRange) {
				newIndex = std::min(
					(newIndex < 0) ? (count - 1) : (newIndex + 1),
					count - 1);
				handledNav = true;
			}
			break;
		case Qt::Key_Up:
			if (plainKey || shiftRange) {
				newIndex = std::max(
					(newIndex < 0) ? (count - 1) : (newIndex - 1),
					0);
				handledNav = true;
			}
			break;
		case Qt::Key_PageDown: {
			if (plainKey) {
				if (newIndex < 0) {
					newIndex = count - 1;
				} else {
					const auto pageHeight = _visibleAreaBottom
						- _visibleAreaTop;
					auto remaining = pageHeight;
					while (newIndex + 1 < count && remaining > 0) {
						++newIndex;
						const auto rect = accessibilityChildRect(newIndex);
						remaining -= rect.height();
					}
				}
				handledNav = true;
			}
			break;
		}
		case Qt::Key_PageUp: {
			if (plainKey) {
				if (newIndex < 0) {
					newIndex = count - 1;
				} else {
					const auto pageHeight = _visibleAreaBottom
						- _visibleAreaTop;
					auto remaining = pageHeight;
					while (newIndex - 1 >= 0 && remaining > 0) {
						--newIndex;
						const auto rect = accessibilityChildRect(newIndex);
						remaining -= rect.height();
					}
				}
				handledNav = true;
			}
			break;
		}
		case Qt::Key_Home:
			if (edgeKey) {
				newIndex = 0;
				handledNav = true;
			}
			break;
		case Qt::Key_End:
			if (edgeKey) {
				newIndex = count - 1;
				handledNav = true;
			}
			break;
		default:
			break;
		}
		if (handledNav) {
			if (e->key() == Qt::Key_Home) {
				_pendingAccessibilityJump = PendingAccessibilityJump::Top;
				_pendingAccessibilityJumpDeadline = crl::now() + 1500;
			} else if (e->key() == Qt::Key_End) {
				_pendingAccessibilityJump = PendingAccessibilityJump::Bottom;
				_pendingAccessibilityJumpDeadline = crl::now() + 1500;
			} else {
				_pendingAccessibilityJump = PendingAccessibilityJump::None;
			}
			const auto isJumpKey = (e->key() == Qt::Key_PageDown)
				|| (e->key() == Qt::Key_PageUp)
				|| (e->key() == Qt::Key_Home)
				|| (e->key() == Qt::Key_End);
			if (newIndex != _accessibilityFocusedIndex
				&& newIndex >= 0
				&& newIndex < count) {
				const auto targetRow = accessibleRowAt(newIndex);
				const auto item = (targetRow
					&& (targetRow->kind == HistoryView::AccessibleHistoryRow::Kind::Message
						|| targetRow->kind == HistoryView::AccessibleHistoryRow::Kind::GroupPart))
					? targetRow->item.get()
					: nullptr;
				const auto targetKind = targetRow
					? targetRow->kind
					: HistoryView::AccessibleHistoryRow::Kind::Message;
				const auto targetGroupPart = targetRow
					? targetRow->groupPartIndex
					: -1;
				const auto rect = accessibilityChildRect(newIndex);
				if (!rect.isEmpty()) {
					if (rect.top() < _visibleAreaTop) {
						_scroll->scrollToY(rect.top());
					} else if (rect.bottom() > _visibleAreaBottom) {
						_scroll->scrollToY(
							rect.bottom()
								- (_visibleAreaBottom
									- _visibleAreaTop));
					}
				}
				auto resolvedIndex = newIndex;
				const auto &refreshedRows = accessibleRows();
				const auto refreshedCount = int(refreshedRows.size());
				if (refreshedCount > 0) {
					if (item) {
						for (auto i = 0; i != refreshedCount; ++i) {
							if (refreshedRows[i].kind == targetKind
								&& refreshedRows[i].item.get() == item
								&& refreshedRows[i].groupPartIndex == targetGroupPart) {
								resolvedIndex = i;
								break;
							}
						}
					}
					resolvedIndex = std::clamp(resolvedIndex, 0, refreshedCount - 1);
				} else {
					resolvedIndex = -1;
				}
				if (resolvedIndex >= 0) {
					if (shiftRange) {
						extendAccessibilitySelection(
							_accessibilityFocusedIndex,
							resolvedIndex);
					} else {
						_accessibilitySelectionAnchor = nullptr;
					}
					const auto wasSame = (resolvedIndex == _accessibilityFocusedIndex
						&& item == _accessibilityFocusedItem);
					setAccessibilityFocusedItem(resolvedIndex, item);
					if (wasSame && isJumpKey) {
						announceAccessibilityFocus(resolvedIndex);
					}
					if (_widget->markingMessagesRead() && item) {
						session().data().histories().readInboxTill(item);
					}
				}
			} else if (_accessibilityFocusedIndex >= 0) {
				const auto rect = accessibilityChildRect(
					_accessibilityFocusedIndex);
				if (!rect.isEmpty()) {
					if (rect.top() < _visibleAreaTop) {
						_scroll->scrollToY(rect.top());
					} else if (rect.bottom() > _visibleAreaBottom) {
						_scroll->scrollToY(
							rect.bottom()
								- (_visibleAreaBottom
									- _visibleAreaTop));
					}
				}
				if (isJumpKey) {
					announceAccessibilityFocus(_accessibilityFocusedIndex);
				}
			}
			e->accept();
			return;
		}

		if (e->key() == Qt::Key_Space
			|| e->key() == Qt::Key_Return
			|| e->key() == Qt::Key_Enter) {
			if (e->key() == Qt::Key_Space && modifiers == Qt::ControlModifier) {
				_accessibilitySelectionAnchor = nullptr;
				toggleMessageSelection();
				e->accept();
				return;
			} else if (modifiers == Qt::NoModifier) {
				if (hasSelectedItems()) {
					_accessibilitySelectionAnchor = nullptr;
					toggleMessageSelection();
					e->accept();
					return;
				}
				playPauseFocusedMedia();
				e->accept();
				return;
			}
		}
	}

	if (e->key() == Qt::Key_Escape) {
		_widget->escape();
	} else if (e == QKeySequence::Copy
		&& canCopySelected()) {
		copySelectedText();
	} else if (HistoryView::IsCopyWithImageTextShortcut(e, &session())
		&& canCopySelected()) {
		copySelectedText(true);
#ifdef Q_OS_MACOS
	} else if (e->key() == Qt::Key_E
		&& e->modifiers().testFlag(Qt::ControlModifier)
		&& !showCopyRestrictionForSelected()) {
		TextUtilities::SetClipboardText(getSelectedText(), QClipboard::FindBuffer);
#endif // Q_OS_MACOS
	} else if (e == QKeySequence::Delete || e->key() == Qt::Key_Backspace) {
		auto selectedState = getSelectionState();
		if (selectedState.count > 0
			&& selectedState.canDeleteCount == selectedState.count) {
			_widget->confirmDeleteSelected();
		}
	} else if (HistoryView::KeyboardTextSelection::IsExtendKey(e->key())
		&& (e->modifiers() & Qt::ShiftModifier)
		&& hasSelectedText()) {
		const auto view = viewByItem(_selectedTextItem);
		const auto next = view
			? _keyboardTextSelection.extend(
				view,
				_selectedTextSelection,
				e->key(),
				e->modifiers())
			: std::optional<MessageSelection>();
		if (next) {
			setTextSelection(view, *next);
			e->accept();
		} else {
			e->ignore();
		}
	} else if (!(e->modifiers() & ~Qt::ShiftModifier)
		&& e->key() != Qt::Key_Shift) {
		_widget->tryProcessKeyInput(e);
	} else {
		e->ignore();
	}
}

void HistoryInner::markReadMetricsStale() {
	_readMetricsStale = true;
	update();
}

void HistoryInner::registerReadMetricsActivity() {
	if (_widget->countingReads()) {
		_readMetricsTracker->registerActivity();
	}
}

void HistoryInner::refreshReadMetricsScreen() {
	_readMetricsTracker->setScreenActive(_widget->countingReads());
}

void HistoryInner::checkActivation() {
	refreshReadMetricsScreen();
	if (!_widget->markingMessagesRead()) {
		return;
	}
	adjustCurrent(_visibleAreaBottom);
	if (_history->loadedAtBottom() && _visibleAreaBottom >= height()) {
		// Clear possible message notifications.
		// Side-effect: Also clears all notifications from forum topics.
		Core::App().notifications().clearFromHistory(_history);
	}
	if (_curHistory != _history || _history->isEmpty()) {
		return;
	}
	auto block = _history->blocks[_curBlock].get();
	auto view = block->messages[_curItem].get();
	while (_curBlock > 0 || _curItem > 0) {
		const auto bottom = itemTop(view) + view->height();
		if (_visibleAreaBottom >= bottom) {
			break;
		}
		if (_curItem > 0) {
			view = block->messages[--_curItem].get();
		} else {
			while (_curBlock > 0) {
				block = _history->blocks[--_curBlock].get();
				_curItem = block->messages.size();
				if (_curItem > 0) {
					view = block->messages[--_curItem].get();
					break;
				}
			}
		}
	}
	session().data().histories().readInboxTill(view->data());
}

void HistoryInner::recountHistoryGeometry(bool initial) {
	invalidateAccessibleElements();
	_contentWidth = _scroll->width();

	if (_history->hasPendingResizedItems()
		|| (_migrated && _migrated->hasPendingResizedItems())) {
		_recountedAfterPendingResizedItems = true;
	}
	const auto aboutAboveHistory = _aboutView && _aboutView->aboveHistory();
	const auto visibleHeight = _scroll->height();
	auto oldHistoryMarginTop = std::max(
		visibleHeight - historyHeight() - _historyMarginBottom,
		0);
	if (aboutAboveHistory) {
		accumulate_max(oldHistoryMarginTop, _aboutView->height);
	}

	updateBotInfo(false);

	_history->resizeToWidth(_contentWidth);
	if (_migrated) {
		_migrated->resizeToWidth(_contentWidth);
	}

	// With migrated history we perhaps do not need to display
	// the first _history message date (just skip it by height).
	_historySkipHeight = 0;
	if (_migrated
		&& _migrated->loadedAtBottom()
		&& _history->loadedAtTop()) {
		if (const auto first = _history->findFirstNonEmpty()) {
			if (const auto last = _migrated->findLastNonEmpty()) {
				if (first->dateTime().date() == last->dateTime().date()) {
					const auto dateHeight = first->displayedDateHeight();
					if (_migrated->height() > dateHeight) {
						_historySkipHeight += dateHeight;
					}
				}
			}
		}
	}

	if (_prependAnchorId) {
		const auto id = base::take(_prependAnchorId);
		const auto history = _history->scrollTopItem
			? _history.get()
			: ((_migrated && _migrated->scrollTopItem) ? _migrated : nullptr);
		const auto anchor = history ? history->scrollTopItem : nullptr;
		if (anchor && anchor->data()->fullId() == id) {
			const auto delta = anchor->displayedDateHeight()
				- _prependAnchorDateHeight;
			if (delta) {
				history->scrollTopOffset += delta;
			}
		}
	}

	if (_thanosController) {
		_thanosController->applyPrependBaseline(historyHeight());
	}

	if (const auto view = _aboutView ? _aboutView->view() : nullptr) {
		_aboutView->height = view->resizeGetHeight(_contentWidth);
		if (aboutAboveHistory) {
			_aboutView->top = std::min(
				_historyMarginTop - _aboutView->height,
				std::max(0, (_scroll->height() - _aboutView->height) / 2));
		} else {
			_aboutView->top = std::max(
				std::max(0, (_scroll->height() - _aboutView->height) / 2),
				_historyMarginTop + historyHeight() - _historyMarginBottom);
		}
	} else if (_aboutView) {
		_aboutView->top = _aboutView->height = 0;
	}

	auto newHistoryMarginTop = std::max(
		visibleHeight - historyHeight() - _historyMarginBottom,
		0);
	if (aboutAboveHistory) {
		accumulate_max(newHistoryMarginTop, _aboutView->height);
	}

	const auto marginDelta = newHistoryMarginTop - oldHistoryMarginTop;
	if (!initial && marginDelta) {
		if (_history->scrollTopItem) {
			_history->scrollTopOffset += marginDelta;
		} else if (_migrated && _migrated->scrollTopItem) {
			_migrated->scrollTopOffset += marginDelta;
		}
	}
	if (_pendingAccessibilityJump != PendingAccessibilityJump::None) {
		InvokeQueued(this, [=] {
			resolvePendingAccessibilityJump();
		});
	}
}

void HistoryInner::updateBotInfo(bool recount) {
	if (!_aboutView) {
		return;
	} else if (_aboutView->refresh() && recount && _contentWidth > 0) {
		const auto view = _aboutView->view();
		const auto now = view ? view->resizeGetHeight(_contentWidth) : 0;
		if (_aboutView->height != now) {
			_aboutView->height = now;
			updateSize();
		}
	}
}

bool HistoryInner::wasSelectedText() const {
	return _wasSelectedText;
}

void HistoryInner::visibleAreaUpdated(int top, int bottom) {
	auto scrolledUp = (top < _visibleAreaTop);
	_visibleAreaTop = top;
	_visibleAreaBottom = bottom;
	markReadMetricsStale();
	const auto visibleAreaHeight = bottom - top;

	// if history has pending resize events we should not update scrollTopItem
	if (hasPendingResizedItems()) {
		return;
	}

	if (bottom >= _historyMarginTop + historyHeight() + _historyMarginBottom) {
		_history->forgetScrollState();
		if (_migrated) {
			_migrated->forgetScrollState();
		}
	} else {
		int htop = historyTop(), mtop = migratedTop();
		if ((htop >= 0 && top >= htop) || mtop < 0) {
			_history->countScrollState(top - htop);
			if (_migrated) {
				_migrated->forgetScrollState();
			}
		} else if (mtop >= 0 && top >= mtop) {
			_history->forgetScrollState();
			_migrated->countScrollState(top - mtop);
		} else {
			_history->countScrollState(top - htop);
			if (_migrated) {
				_migrated->forgetScrollState();
			}
		}
	}
	if (scrolledUp) {
		_scrollDateAfterDayCrossing = false;
		_scrollDateCheck.call();
	} else {
		scrollDateCheckDownward();
	}

	// Unload userpics.
	if (_userpics.size() > kClearUserpicsAfter) {
		_userpicsCache = std::move(_userpics);
	}

	// Unload lottie animations.
	const auto pages = kUnloadHeavyPartsPages;
	const auto from = _visibleAreaTop - pages * visibleAreaHeight;
	const auto till = _visibleAreaBottom + pages * visibleAreaHeight;
	session().data().unloadHeavyViewParts(_elementDelegate, from, till);
	if (_migratedElementDelegate) {
		session().data().unloadHeavyViewParts(
			_migratedElementDelegate,
			from,
			till);
	}
	checkActivation();

	_emojiInteractions->visibleAreaUpdated(
		_visibleAreaTop,
		_visibleAreaBottom);

	if (_overlayHost) {
		_overlayHost->updatePosition();
	}
}

bool HistoryInner::displayScrollDate() const {
	return (_visibleAreaTop <= height() - 2 * (_visibleAreaBottom - _visibleAreaTop));
}

void HistoryInner::scrollDateCheck() {
	auto newScrollDateItem = _history->scrollTopItem ? _history->scrollTopItem : (_migrated ? _migrated->scrollTopItem : nullptr);
	auto newScrollDateItemTop = _history->scrollTopItem ? _history->scrollTopOffset : (_migrated ? _migrated->scrollTopOffset : 0);
	//if (newScrollDateItem && !displayScrollDate()) {
	//	if (!_history->isEmpty() && newScrollDateItem->date.date() == _history->blocks.back()->messages.back()->data()->date.date()) {
	//		newScrollDateItem = nullptr;
	//	}
	//}
	if (!newScrollDateItem) {
		_scrollDateLastItem = nullptr;
		_scrollDateLastItemTop = 0;
		scrollDateHide();
	} else if (newScrollDateItem != _scrollDateLastItem || newScrollDateItemTop != _scrollDateLastItemTop) {
		// Show scroll date only if it is not the initial onScroll() event (with empty _scrollDateLastItem).
		if (_scrollDateLastItem && !_scrollDateShown) {
			toggleScrollDateShown();
		}
		_scrollDateLastItem = newScrollDateItem;
		_scrollDateLastItemTop = newScrollDateItemTop;
		_scrollDateHideTimer.callOnce(kScrollDateHideTimeout);
	}
}

void HistoryInner::scrollDateCheckDownward() {
	const auto current = _history->scrollTopItem
		? _history->scrollTopItem
		: (_migrated ? _migrated->scrollTopItem : nullptr);
	const auto currentTop = _history->scrollTopItem
		? _history->scrollTopOffset
		: (_migrated ? _migrated->scrollTopOffset : 0);
	const auto previous = _scrollDateLastItem;
	const auto previousDay = previous
		? previous->dateTime().date()
		: QDate();
	const auto currentDay = current
		? current->dateTime().date()
		: QDate();
	const auto crossedDay = previous
		&& current
		&& previousDay.isValid()
		&& currentDay.isValid()
		&& (previousDay != currentDay);
	_scrollDateLastItem = current;
	_scrollDateLastItemTop = currentTop;
	if (crossedDay) {
		if (!_scrollDateShown) {
			toggleScrollDateShown();
		}
		_scrollDateAfterDayCrossing = true;
		_scrollDateHideTimer.callOnce(
			kScrollDateHideOnDayCrossingTimeout);
	} else if (!_scrollDateAfterDayCrossing) {
		scrollDateHideByTimer();
	}
}

void HistoryInner::scrollDateHideByTimer() {
	_scrollDateHideTimer.cancel();
	_scrollDateAfterDayCrossing = false;
	if (!_scrollDateLink || ClickHandler::getPressed() != _scrollDateLink) {
		scrollDateHide();
	}
}

void HistoryInner::scrollDateHide() {
	if (_scrollDateShown) {
		toggleScrollDateShown();
	}
}

void HistoryInner::keepScrollDateForNow() {
	if (!_scrollDateShown && _scrollDateLastItem && _scrollDateOpacity.animating()) {
		toggleScrollDateShown();
	}
	_scrollDateHideTimer.callOnce(kScrollDateHideTimeout);
}

void HistoryInner::toggleScrollDateShown() {
	_scrollDateShown = !_scrollDateShown;
	auto from = _scrollDateShown ? 0. : 1.;
	auto to = _scrollDateShown ? 1. : 0.;
	_scrollDateOpacity.start([this] { repaintScrollDateCallback(); }, from, to, st::historyDateFadeDuration);
}

void HistoryInner::repaintScrollDateCallback() {
	int updateTop = _visibleAreaTop;
	int updateHeight = st::msgServiceMargin.top() + st::msgServicePadding.top() + st::msgServiceFont->height + st::msgServicePadding.bottom();
	if (_history->hasForumThreadBars()) {
		updateHeight *= 2;
	}
	update(0, updateTop, width(), updateHeight);
}

void HistoryInner::setItemsRevealHeight(int revealHeight) {
	_revealHeight = revealHeight;
}

const std::vector<Ui::CollapseGap> &HistoryInner::collapseGaps() const {
	static const auto kNone = std::vector<Ui::CollapseGap>();
	return _thanosController ? _thanosController->renderGaps() : kNone;
}

void HistoryInner::collapseGapsUpdated() {
	updateSize();
}


void HistoryInner::changeItemsRevealHeight(int revealHeight) {
	if (_revealHeight == revealHeight) {
		return;
	}
	_revealHeight = revealHeight;
	updateSize();
}

void HistoryInner::updateSize() {
	if (_thanosController) {
		_thanosController->flushRemovals(historyHeight() - _revealHeight);
	}
	const auto visibleHeight = _scroll->height();
	auto collapseGapTotal = 0;
	for (const auto &gap : collapseGaps()) {
		collapseGapTotal += gap.height;
	}
	const auto itemsHeight = historyHeight() - _revealHeight + collapseGapTotal;
	const auto aboutAboveHistory = _aboutView && _aboutView->aboveHistory();
	const auto aboutBelowHistory = _aboutView && !aboutAboveHistory;
	auto newHistoryMarginBottom = st::historyPaddingBottom;
	if (aboutBelowHistory) {
		accumulate_max(newHistoryMarginBottom, _aboutView->height);
	}
	auto newHistoryMarginTop = std::max(
		visibleHeight - itemsHeight - newHistoryMarginBottom,
		0);
	if (aboutAboveHistory) {
		accumulate_max(newHistoryMarginTop, _aboutView->height);
	}

	if (_aboutView && _aboutView->height > 0) {
		if (aboutAboveHistory) {
			_aboutView->top = std::min(
				newHistoryMarginTop - _aboutView->height,
				std::max(0, (_scroll->height() - _aboutView->height) / 2));
		} else {
			_aboutView->top = std::max(
				std::max(0, (_scroll->height() - _aboutView->height) / 2),
				(newHistoryMarginTop
					+ itemsHeight
					+ newHistoryMarginBottom
					- _aboutView->height));
		}
	}

	if (_historyMarginTop != newHistoryMarginTop) {
		if (_thanosController) {
			_thanosController->shiftGaps(
				newHistoryMarginTop - _historyMarginTop);
		}
		_historyMarginTop = newHistoryMarginTop;
	}
	if (_historyMarginBottom != newHistoryMarginBottom) {
		_historyMarginBottom = newHistoryMarginBottom;
	}

	const auto newHeight = _historyMarginTop
		+ itemsHeight
		+ _historyMarginBottom;
	if (width() != _scroll->width() || height() != newHeight) {
		resize(_scroll->width(), newHeight);

		if (!_revealHeight) {
			mouseActionUpdate(QCursor::pos());
		}
	} else {
		update();
	}

	if (_thanosController) {
		_thanosController->pinScroll();
	}
}

void HistoryInner::setShownPinned(HistoryItem *item) {
	_pinnedItem = item;
}

void HistoryInner::enterEventHook(QEnterEvent *e) {
	_mouseActive = true;
	mouseActionUpdate(QCursor::pos());
	return RpWidget::enterEventHook(e);
}

void HistoryInner::leaveEventHook(QEvent *e) {
	_reactionsManager->updateButton({ .cursorLeft = true });
	_replyButtonManager->updateButton({});
	if (auto item = Element::Hovered()) {
		repaintItem(item);
		Element::Hovered(nullptr);
	}
	ClickHandler::clearActive();
	Ui::Tooltip::Hide();
	if (!ClickHandler::getPressed() && _cursor != style::cur_default) {
		_cursor = style::cur_default;
		setCursor(_cursor);
	}
	_mouseActive = false;
	return RpWidget::leaveEventHook(e);
}

void HistoryInner::setupThanosEffect() {
	const auto history = _history;
	const auto migrated = [=] { return _migrated; };
	_thanosController = std::make_unique<Ui::ThanosEffectController>(
		&session(),
		Ui::ThanosEffectController::Delegate{
			.viewForItem = [=](not_null<const HistoryItem*> item)
					-> HistoryView::Element* {
				if (item->history() != history
					&& item->history() != migrated()) {
					return nullptr;
				}
				return item->mainView();
			},
			.itemTop = [=](not_null<const HistoryView::Element*> view) {
				return itemTop(view);
			},
			.visibleAreaTop = [=] { return _visibleAreaTop; },
			.visibleAreaBottom = [=] { return _visibleAreaBottom; },
			.contentWidth = [=] { return width(); },
			.contentHeight = [=] {
				return historyHeight() - _revealHeight;
			},
			.preparePaintContext = [=](QRect clip) {
				return preparePaintContext(clip);
			},
			.window = [=]() -> QWidget* { return window(); },
			.scrollTop = [=] { return _scroll->scrollTop(); },
			.scrollTopMax = [=] { return _scroll->scrollTopMax(); },
			.scrollWidget = [=]() -> not_null<QWidget*> {
				return _scroll;
			},
			.scrollToY = [=](int y) {
				_widget->synteticScrollToY(y);
			},
			.collapseGapsUpdated = [=] { collapseGapsUpdated(); },
		},
		lifetime());

	session().data().viewAboutToBeRemoved(
	) | rpl::on_next([=](Data::ViewRemoval removal) {
		if (removal.reason == Data::ViewRemovalReason::Removed) {
			_thanosController->captureOnRemoval(removal.view->data());
		}
	}, lifetime());
}

HistoryInner::~HistoryInner() {
	if (_overlayHost) {
		_overlayHost->hide();
	}
	_aboutView = nullptr;
	for (const auto &item : _animatedStickersPlayed) {
		if (const auto view = item->mainView()) {
			if (const auto media = view->media()) {
				media->stickerClearLoopPlayed();
			}
		}
	}
	_history->delegateMixin()->setCurrent(nullptr);
	if (_migrated) {
		_migrated->delegateMixin()->setCurrent(nullptr);
	}
	delete _menu;
	_mouseAction = MouseAction::None;
}

bool HistoryInner::focusNextPrevChild(bool next) {
	if (!Ui::ScreenReaderModeActive()
		&& (hasSelectedItems() || hasSelectedText())) {
		clearSelected();
		return true;
	}
	if (Ui::ScreenReaderModeActive() && _accessibilityFocusedIndex >= 0) {
		const auto &subItems = computeInteractiveSubItems(
			_accessibilityFocusedIndex);
		if (!subItems.empty()) {
			if (next) {
				if (_accessibilitySubItemIndex + 1 < int(subItems.size())) {
					setAccessibilitySubItemFocus(
						_accessibilityFocusedIndex,
						_accessibilitySubItemIndex + 1);
					return true;
				}
				_accessibilitySubItemIndex = -1;
			} else {
				if (_accessibilitySubItemIndex > 0) {
					setAccessibilitySubItemFocus(
						_accessibilityFocusedIndex,
						_accessibilitySubItemIndex - 1);
					return true;
				} else if (_accessibilitySubItemIndex == 0) {
					_accessibilitySubItemIndex = -1;
					announceAccessibilityFocus(_accessibilityFocusedIndex);
					return true;
				}
			}
		}
	}
	return RpWidget::focusNextPrevChild(next);
}

void HistoryInner::adjustCurrent(int32 y) const {
	auto gapShift = 0;
	for (const auto &gap : collapseGaps()) {
		if (y < gap.absY + gapShift) {
			break;
		}
		gapShift += gap.height;
	}
	y -= gapShift;

	int32 htop = historyTop(), hdrawtop = historyDrawTop(), mtop = migratedTop();
	_curHistory = nullptr;
	if (mtop >= 0) {
		adjustCurrent(y - mtop, _migrated);
	}
	if (htop >= 0 && hdrawtop >= 0 && (mtop < 0 || y >= hdrawtop)) {
		adjustCurrent(y - htop, _history);
	}
}

void HistoryInner::adjustCurrent(int32 y, History *history) const {
	Expects(!history->isEmpty());

	_curHistory = history;
	if (_curBlock >= history->blocks.size()) {
		_curBlock = history->blocks.size() - 1;
		_curItem = 0;
	}
	while (history->blocks[_curBlock]->y() > y && _curBlock > 0) {
		--_curBlock;
		_curItem = 0;
	}
	while (history->blocks[_curBlock]->y() + history->blocks[_curBlock]->height() <= y && _curBlock + 1 < history->blocks.size()) {
		++_curBlock;
		_curItem = 0;
	}
	auto block = history->blocks[_curBlock].get();
	if (_curItem >= block->messages.size()) {
		_curItem = block->messages.size() - 1;
	}
	auto by = block->y();
	while (block->messages[_curItem]->y() + by > y && _curItem > 0) {
		--_curItem;
	}
	while (block->messages[_curItem]->y() + block->messages[_curItem]->height() + by <= y && _curItem + 1 < block->messages.size()) {
		++_curItem;
	}
}

auto HistoryInner::prevItem(Element *view) -> Element* {
	if (!view) {
		return nullptr;
	} else if (const auto result = view->previousDisplayedInBlocks()) {
		return result;
	} else if (view->history() == _history
		&& _migrated
		&& _history->loadedAtTop()
		&& !_migrated->isEmpty()
		&& _migrated->loadedAtBottom()) {
		return _migrated->findLastDisplayed();
	}
	return nullptr;
}

auto HistoryInner::nextItem(Element *view) -> Element* {
	if (!view) {
		return nullptr;
	} else if (const auto result = view->nextDisplayedInBlocks()) {
		return result;
	} else if (view->history() == _migrated
		&& _migrated->loadedAtBottom()
		&& _history->loadedAtTop()
		&& !_history->isEmpty()) {
		return _history->findFirstDisplayed();
	}
	return nullptr;
}

bool HistoryInner::canCopySelected() const {
	return hasSelectedItems()
		|| (hasSelectedText() && !_selectedTextSelection.empty())
		|| _widgetSelection->has();
}

bool HistoryInner::canDeleteSelected() const {
	const auto selectedState = getSelectionState();
	return (selectedState.count > 0)
		&& (selectedState.count == selectedState.canDeleteCount);
}

HistoryView::SelectionModeResult HistoryInner::inSelectionMode() const {
	const auto inSelectionMode = [&] {
		if (hasSelectedItems()) {
			return true;
		}
		const auto isSelecting = _mouseAction == MouseAction::Selecting;
		if (isSelecting && _dragSelFrom && _dragSelTo) {
			return true;
		} else if (_chooseForReportReason.has_value()) {
			return true;
		} else if (_lastInSelectionMode && isSelecting) {
			return true;
		}
		return false;
	}();
	const auto now = inSelectionMode;
	if (_lastInSelectionMode != now) {
		_lastInSelectionMode = now;
		if (now && _overlayHost) {
			_overlayHost->hide();
		}
		if (_inSelectionModeAnimation.animating()) {
			const auto progress = !now
				? _inSelectionModeAnimation.value(0.)
				: 1. - _inSelectionModeAnimation.value(0.);
			_inSelectionModeAnimation.change(
				now ? 1. : 0.,
				st::universalDuration * (1. - progress));
		} else {
			_inSelectionModeAnimation.stop();
			_inSelectionModeAnimation.start(
				[this] {
					const_cast<HistoryInner*>(this)->update(
						QRect(
							0,
							_visibleAreaTop,
							width(),
							_visibleAreaBottom - _visibleAreaTop));
				},
				now ? 0. : 1.,
				now ? 1. : 0.,
				st::universalDuration);
		}
	}
	return { now, _inSelectionModeAnimation.value(now ? 1. : 0.) };
}

HistoryView::SelectionModeResult HistoryInner::inSelectionMode(
		const Element *) const {
	return inSelectionMode();
}

bool HistoryInner::elementIntersectsRange(
		not_null<const Element*> view,
		int from,
		int till) const {
	const auto top = itemTop(view);
	if (top < 0) {
		return false;
	}
	const auto bottom = top + view->height();
	return (top < till && bottom > from);
}

void HistoryInner::elementStartStickerLoop(
		not_null<const Element*> view) {
	_animatedStickersPlayed.emplace(view->data());
}

void HistoryInner::elementShowPollResults(
		not_null<PollData*> poll,
		FullMsgId context) {
	_controller->showPollResults(poll, context);
}

HistoryView::ElementOverlayHost &HistoryInner::ensureOverlayHost() {
	if (!_overlayHost) {
		_overlayHost = std::make_unique<HistoryView::ElementOverlayHost>(
			this,
			[=](not_null<const Element*> view) {
				return itemTop(view);
			});
	}
	return *_overlayHost;
}

void HistoryInner::elementShowAddPollOption(
		not_null<HistoryView::Element*> view,
		not_null<PollData*> poll,
		FullMsgId context,
		QRect optionRect) {
	HistoryView::ShowAddPollOptionOverlay(
		ensureOverlayHost(),
		this,
		view,
		poll,
		context,
		_controller,
		_controller->chatStyle());
}

void HistoryInner::elementSubmitAddPollOption(FullMsgId context) {
	if (_overlayHost) {
		_overlayHost->triggerSubmit(context);
	}
}

void HistoryInner::hideElementOverlay() {
	if (_overlayHost) {
		_overlayHost->hide();
	}
}

void HistoryInner::elementOpenPhoto(
		not_null<PhotoData*> photo,
		FullMsgId context) {
	const auto draw = Data::CanSendAnyOf(
		_history->peer,
		Data::FilesSendRestrictions());
	_controller->openPhoto(photo, { .id = context, .showDrawButton = draw });
}

void HistoryInner::elementOpenDocument(
		not_null<DocumentData*> document,
		FullMsgId context,
		bool showInMediaView) {
	const auto showDrawButton = Data::CanSendAnyOf(
		_history->peer,
		Data::FilesSendRestrictions());
	_controller->openDocument(
		document,
		showInMediaView,
		{ .id = context, .showDrawButton = showDrawButton });
}

void HistoryInner::elementCancelUpload(const FullMsgId &context) {
	if (const auto item = session().data().message(context)) {
		_controller->cancelUploadLayer(item);
	}
}

void HistoryInner::elementTransferProgressChanged(
		not_null<const Element*> view,
		int percent) {
	if (!Ui::ScreenReaderModeActive()) {
		return;
	}
	const auto &rows = accessibleRows();
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	for (auto row = 0, n = int(rows.size()); row != n; ++row) {
		if (rows[row].view == view.get()
			&& (rows[row].kind == Kind::Message
				|| rows[row].kind == Kind::GroupPart)) {
			if (accessibilityChildHasValue(row)) {
				accessibilityChildValueChanged(row);
				const auto &active = computeActiveColumns(row);
				const auto it = ranges::find(
					active,
					HistoryView::MessageSubItem::Download);
				if (it != end(active)) {
					accessibilityChildSubItemValueChanged(
						row,
						int(it - begin(active)));
				}
			}
			const auto bucketChanged
				= view->updateAccessibleProgressBucket(percent);
			if ((percent >= 100)
				|| (bucketChanged && row == _accessibilityFocusedIndex)) {
				accessibilityChildNameChanged(row);
			}
		}
	}
}

void HistoryInner::elementShowTooltip(
		const TextWithEntities &text,
		Fn<void()> hiddenCallback) {
	_widget->showInfoTooltip(text, std::move(hiddenCallback));
}

void HistoryInner::elementShowHiddenSenderTooltip(
		FullMsgId itemId,
		const TextWithEntities &text) {
	auto area = QRect();
	if (const auto item = _controller->session().data().message(itemId)) {
		if (const auto view = viewByItem(item)) {
			const auto tooltip
				= view->Get<HistoryView::HiddenSenderTooltip>();
			const auto top = itemTop(view);
			if (tooltip && !tooltip->linkRect.isEmpty() && top >= 0) {
				const auto local = tooltip->linkRect;
				area = QRect(
					mapToGlobal(QPoint(local.x(), top + local.y())),
					local.size());
			}
		}
	}
	_widget->showHiddenSenderTooltip(area, text);
}

bool HistoryInner::elementAnimationsPaused() {
	return _controller->isGifPausedAtLeastFor(Window::GifPauseReason::Any);
}

void HistoryInner::elementSendBotCommand(
		const QString &command,
		const FullMsgId &context) {
	_widget->sendBotCommand({ _history->peer, command, context });
}

void HistoryInner::elementSearchInList(
		const QString &query,
		const FullMsgId &context) {
	const auto inChat = Dialogs::Key(_history);
	_controller->searchMessages(query, inChat);
}

void HistoryInner::elementHandleViaClick(not_null<UserData*> bot) {
	_widget->insertBotCommand('@' + bot->username());
}

HistoryView::ElementChatMode HistoryInner::elementChatMode() {
	using Mode = HistoryView::ElementChatMode;
	return _isChatWide
		? Mode::Wide
		: _removeFromUserpics
		? Mode::Narrow
		: Mode::Default;
}

not_null<Ui::PathShiftGradient*> HistoryInner::elementPathShiftGradient() {
	return _pathGradient.get();
}

void HistoryInner::elementReplyTo(const FullReplyTo &to) {
	return _widget->replyToMessage(to);
}

void HistoryInner::elementStartInteraction(not_null<const Element*> view) {
	_controller->emojiInteractions().startOutgoing(view);
}

void HistoryInner::elementStartPremium(
		not_null<const Element*> view,
		Element *replacing) {
	const auto already = !_emojiInteractions->playPremiumEffect(
		view,
		replacing);
	_animatedStickersPlayed.emplace(view->data());
	if (already) {
		_widget->showPremiumStickerTooltip(view);
	}
}

void HistoryInner::elementCancelPremium(not_null<const Element*> view) {
	_emojiInteractions->cancelPremiumEffect(view);
}

void HistoryInner::elementStartEffect(
		not_null<const Element*> view,
		Element *replacing) {
	_emojiInteractions->playEffect(view);
}

HistoryView::GramReadLine *HistoryInner::elementGramReadLine() {
	if (!_gramReadLine) {
		_gramReadLine = std::make_unique<HistoryView::GramReadLine>([=] {
			update();
		});
	}
	return _gramReadLine.get();
}

auto HistoryInner::getSelectionState() const
-> HistoryView::TopBarWidget::SelectedState {
	auto result = HistoryView::TopBarWidget::SelectedState {};
	for (const auto &item : _selected) {
		++result.count;
		if (item->isEphemeral() || item->canDelete()) {
			++result.canDeleteCount;
		}
		if (item->allowsForward()) {
			++result.canForwardCount;
		}
	}
	result.textSelected = (hasSelectedText()
			&& !_selectedTextSelection.empty())
		|| _widgetSelection->has();
	return result;
}

void HistoryInner::clearSelected(bool onlyTextSelection) {
	auto changed = false;
	if (!onlyTextSelection && !_selected.empty()) {
		_selected.clear();
		_accessibilitySelectionAnchor = nullptr;
		changed = true;
	}
	if (_selectedTextItem) {
		clearTextSelection();
		changed = true;
	}
	changed = _widgetSelection->clear() || changed;
	if (changed) {
		_widget->updateTopBarSelection();
		_widget->update();
	}
}

bool HistoryInner::hasSelectedItems() const {
	return !_selected.empty();
}

MessageIdsList HistoryInner::getSelectedItems() const {
	using namespace ranges;

	if (!hasSelectedItems()) {
		return {};
	}

	auto result = ranges::make_subrange(
		_selected.begin(),
		_selected.end()
	) | views::filter([](const auto &item) {
		return !item->isService() && item->isRegular();
	}) | views::transform([](const auto &item) {
		return item->fullId();
	}) | to_vector;

	result |= actions::sort(less{}, [](const FullMsgId &msgId) {
		return peerIsChannel(msgId.peer)
			? msgId.msg
			: (msgId.msg - ServerMaxMsgId);
	});
	return result;
}

MessageIdsList HistoryInner::getSelectedForwardItems() const {
	if (!hasSelectedItems()) {
		return {};
	}
	auto items = HistoryItemsList();
	items.reserve(_selected.size());
	for (const auto &item : _selected) {
		if (!item->isService()
			&& (item->isRegular() || item->isEphemeral())) {
			items.push_back(item);
		}
	}
	ranges::sort(items, ranges::less(), &HistoryItem::position);
	return session().data().itemsToIds(items);
}

std::vector<not_null<HistoryItem*>> HistoryInner::getSelectedEphemeral() const {
	auto result = std::vector<not_null<HistoryItem*>>();
	for (const auto &item : _selected) {
		if (item->isEphemeral()) {
			result.push_back(item);
		}
	}
	return result;
}

void HistoryInner::onTouchSelect() {
	const auto bridge = Tgw::TouchBridge();
	_touchSelect = true;
	_touchMaybeSelecting = true;
	mouseActionStart(_touchPos, Qt::LeftButton, true);
}

auto HistoryInner::reactionButtonParameters(
	not_null<const Element*> view,
	QPoint position,
	const HistoryView::TextState &reactionState) const
-> HistoryView::Reactions::ButtonParameters {
	if (!_useCornerReaction) {
		return {};
	}
	const auto top = itemTop(view);
	if (top < 0
		|| !view->data()->canReact()
		|| _mouseAction == MouseAction::Dragging
		|| _mouseAction == MouseAction::Selecting
		|| inSelectionMode().inSelectionMode) {
		return {};
	}
	auto result = view->reactionButtonParameters(
		position,
		reactionState
	).translated({ 0, top });
	result.visibleTop = _visibleAreaTop;
	result.visibleBottom = _visibleAreaBottom;
	result.globalPointer = _mousePosition;
	return result;
}

auto HistoryInner::replyButtonParameters(
	not_null<const Element*> view,
	QPoint position,
	const HistoryView::TextState &replyState) const
-> HistoryView::ReplyButton::ButtonParameters {
	if (!_useCornerReply) {
		return {};
	}
	const auto top = itemTop(view);
	if (top < 0
		|| _mouseAction == MouseAction::Dragging
		|| inSelectionMode().inSelectionMode) {
		return {};
	}
	auto result = view->replyButtonParameters(
		position,
		replyState
	).translated({ 0, top });
	result.visibleTop = _visibleAreaTop;
	result.visibleBottom = _visibleAreaBottom;
	result.globalPointer = _mousePosition;
	return result;
}

void HistoryInner::mouseActionUpdate() {
	if (hasPendingResizedItems()
		|| (!_mouseActive && !window()->isActiveWindow())) {
		return;
	}

	auto mousePos = mapFromGlobal(_mousePosition);
	auto point = _widget->clampMousePosition(mousePos);

	// Voice message seek support.
	if (const auto pressedView = Element::PressedLink()) {
		if (itemTop(pressedView) >= 0) {
			pressedView->updatePressed(mapPointToItem(mousePos, pressedView));
		}
	}
	_widgetSelection->update();

	auto m = QPoint();

	adjustCurrent(point.y());
	const auto reactionState = _reactionsManager->buttonTextState(point);
	const auto reactionItem = session().data().message(reactionState.itemId);
	const auto reactionView = viewByItem(reactionItem);
	const auto replyBtnState = reactionView
		? HistoryView::TextState()
		: _replyButtonManager->buttonTextState(point);
	const auto replyBtnItem = session().data().message(replyBtnState.itemId);
	const auto replyBtnView = viewByItem(replyBtnItem);
	const auto view = reactionView
		? reactionView
		: replyBtnView
		? replyBtnView
		: (_aboutView
			&& _aboutView->view()
			&& point.y() >= _aboutView->top
			&& point.y() < _aboutView->top + _aboutView->view()->height())
		? _aboutView->view()
		: (_curHistory && !_curHistory->isEmpty())
		? _curHistory->blocks[_curBlock]->messages[_curItem].get()
		: nullptr;
	const auto item = view ? view->data().get() : nullptr;
	if (view) {
		const auto changed = (Element::Moused() != view);
		if (changed) {
			repaintItem(Element::Moused());
			Element::Moused(view);
			repaintItem(Element::Moused());
		}
		m = mapPointToItem(point, view);
		_reactionsManager->updateButton(reactionButtonParameters(
			view,
			m,
			reactionState));
		_replyButtonManager->updateButton(replyButtonParameters(
			view,
			m,
			replyBtnState));
		if (changed) {
			_reactionsItem = item;
		}
		if (view->pointState(m) != PointState::Outside) {
			if (Element::Hovered() != view) {
				repaintItem(Element::Hovered());
				Element::Hovered(view);
				repaintItem(Element::Hovered());
			}
		} else if (Element::Hovered()) {
			repaintItem(Element::Hovered());
			Element::Hovered(nullptr);
		}
	} else {
		if (Element::Moused()) {
			repaintItem(Element::Moused());
			Element::Moused(nullptr);
		}
		_reactionsManager->updateButton({});
		_replyButtonManager->updateButton({});
	}
	if (_mouseActionItem && !viewByItem(_mouseActionItem)) {
		mouseActionCancel();
	}

	TextState dragState;
	auto lnkhost = (ClickHandlerHost*)nullptr;
	auto dragStateUserpic = false;
	auto selectingText = (item == _mouseActionItem)
		&& (view == Element::Hovered())
		&& (_selectedTextItem == item)
		&& hasSelectedText();
	const auto overReaction = reactionView && reactionState.link;
	const auto overReplyBtn = replyBtnView && replyBtnState.link;
	if (overReaction) {
		dragState = reactionState;
		lnkhost = reactionView;
	} else if (overReplyBtn) {
		dragState = replyBtnState;
		lnkhost = _replyButtonManager.get();
	} else if (item) {
		if (item != _mouseActionItem || (m - _dragStartPosition).manhattanLength() >= QApplication::startDragDistance()) {
			if (_mouseAction == MouseAction::PrepareDrag) {
				_mouseAction = MouseAction::Dragging;
				InvokeQueued(this, [=] { performDrag(); });
			} else if (_mouseAction == MouseAction::PrepareSelect) {
				_mouseAction = MouseAction::Selecting;
			}
		}

		auto dateHeight = st::msgServicePadding.bottom() + st::msgServiceFont->height + st::msgServicePadding.top();
		auto scrollDateOpacity = _scrollDateOpacity.value(_scrollDateShown ? 1. : 0.);
		enumerateDates([&](not_null<Element*> view, int itemtop, int dateTop) {
			// stop enumeration if the date is above our point
			if (dateTop + dateHeight <= point.y()) {
				return false;
			}

			const auto displayDate = view->displayDate();
			auto dateInPlace = displayDate;
			if (dateInPlace) {
				const auto correctDateTop = itemtop + st::msgServiceMargin.top();
				dateInPlace = (dateTop < correctDateTop + dateHeight);
			}

			// stop enumeration if we've found a date under the cursor
			if (dateTop <= point.y()) {
				auto opacity = (dateInPlace/* || noFloatingDate*/) ? 1. : scrollDateOpacity;
				if (opacity > 0.) {
					const auto item = view->data();
					auto dateWidth = 0;
					if (const auto date = view->Get<HistoryView::DateBadge>()) {
						dateWidth = date->width;
					} else {
						dateWidth = st::msgServiceFont->width(langDayOfMonthFull(view->dateTime().date()));
					}
					dateWidth += st::msgServicePadding.left() + st::msgServicePadding.right();
					auto dateLeft = st::msgServiceMargin.left();
					auto maxwidth = _contentWidth;
					if (_isChatWide) {
						maxwidth = std::min(
							maxwidth,
							int32(st::msgMaxWidth
								+ 2 * st::msgPhotoSkip
								+ 2 * st::msgMargin.left()));
					}
					auto widthForDate = maxwidth - st::msgServiceMargin.left() - st::msgServiceMargin.left();

					dateLeft += (widthForDate - dateWidth) / 2;

					if (point.x() >= dateLeft && point.x() < dateLeft + dateWidth) {
						if (!_scrollDateLink) {
							_scrollDateLink = std::make_shared<Window::DateClickHandler>(item->history(), view->dateTime().date());
						} else {
							static_cast<Window::DateClickHandler*>(_scrollDateLink.get())->setDate(view->dateTime().date());
						}
						dragState = TextState(
							nullptr,
							_scrollDateLink);
						_dragStateItem = session().data().message(dragState.itemId);
						lnkhost = view;
					}
				}
				return false;
			}
			return true;
		});
		if (!dragState.link) {
			enumerateForumThreadBars([&](not_null<Element*> view, int itemtop, int barTop) {
				// stop the enumeration if the bar is above our point
				if (barTop + dateHeight <= point.y()) {
					return false;
				}

				const auto displayBar = view->displayForumThreadBar();
				auto barInPlace = displayBar;
				if (barInPlace) {
					const auto correctBarTop = itemtop + view->displayedDateHeight() + st::msgServiceMargin.top();
					barInPlace = (barTop < correctBarTop + st::msgServiceMargin.top());
				}

				// stop enumeration if we've found a bar under the cursor
				if (barTop <= point.y()) {
					const auto item = view->data();
					auto barWidth = 0;
					if (const auto bar = view->Get<HistoryView::ForumThreadBar>()) {
						barWidth = bar->width;
					} else {
						barWidth = _forumThreadBarWidth;
					}
					auto barLeft = st::msgServiceMargin.left();
					auto maxwidth = _contentWidth;
					if (_isChatWide) {
						maxwidth = std::min(
							maxwidth,
							int32(st::msgMaxWidth
								+ 2 * st::msgPhotoSkip
								+ 2 * st::msgMargin.left()));
					}
					auto widthForBar = maxwidth - st::msgServiceMargin.left() - st::msgServiceMargin.left();

					barLeft += (widthForBar - barWidth) / 2;

					if (point.x() >= barLeft && point.x() < barLeft + barWidth) {
						if (!_forumThreadBarLink) {
							_forumThreadBarLink = std::make_shared<Window::ForumThreadClickHandler>(item);
						} else {
							static_cast<Window::ForumThreadClickHandler*>(_forumThreadBarLink.get())->update(item);
						}
						dragState = TextState(
							nullptr,
							_forumThreadBarLink);
						_dragStateItem = session().data().message(dragState.itemId);
						lnkhost = view;
					}
				}
				return true;
			});
		}
		if (!dragState.link) {
			StateRequest request;
			if (_mouseAction == MouseAction::Selecting) {
				request.flags |= Ui::Text::StateRequest::Flag::LookupSymbol;
			} else {
				selectingText = false;
			}
			if (base::IsAltPressed()) {
				request.flags &= ~Ui::Text::StateRequest::Flag::LookupLink;
			}
			dragState = view->textState(m, request);
			_dragStateItem = session().data().message(dragState.itemId);
			lnkhost = view;
			if (!dragState.link && m.x() >= st::historyPhotoLeft && m.x() < st::historyPhotoLeft + st::msgPhotoSize) {
				if (!item->isService() && view->hasFromPhoto()) {
					enumerateUserpics([&](not_null<Element*> view, int userpicTop) -> bool {
						// stop enumeration if the userpic is below our point
						if (userpicTop > point.y()) {
							return false;
						}

						// stop enumeration if we've found a userpic under the cursor
						if (point.y() >= userpicTop && point.y() < userpicTop + st::msgPhotoSize) {
							dragState = TextState(nullptr, view->fromPhotoLink());
							dragState.cursor = CursorState::FromPhoto;
							dragStateUserpic = true;
							_dragStateItem = nullptr;
							lnkhost = view;
							return false;
						}
						return true;
					});
				}
			}
		}
	}
	auto lnkChanged = ClickHandler::setActive(dragState.link, lnkhost);
	_dragStateUserpic = dragStateUserpic;
	if (lnkChanged || dragState.cursor != _mouseCursorState) {
		Ui::Tooltip::Hide();
	}
	if (dragState.link
		|| dragState.cursor == CursorState::Date
		|| dragState.cursor == CursorState::Forwarded
		|| dragState.cursor == CursorState::FromPhoto
		|| dragState.customTooltip) {
		Ui::Tooltip::Show(1000, this);
	}

	Qt::CursorShape cur = style::cur_default;
	_acceptsHorizontalScroll = dragState.horizontalScroll;
	if (_mouseAction == MouseAction::None) {
		_mouseCursorState = dragState.cursor;
		if (dragState.link && _mouseCursorState != CursorState::Default) {
			cur = style::cur_pointer;
		} else if (_mouseCursorState == CursorState::Text && !hasSelectedItems()) {
			cur = style::cur_text;
		} else if (_mouseCursorState == CursorState::Date) {
			//cur = style::cur_cross;
		}
	} else if (item) {
		if (_mouseAction == MouseAction::Selecting) {
			if (selectingText) {
				setTextSelection(
					view,
					view->selectionFromStates(
						_mouseTextAnchor,
						dragState,
						HistoryView::MouseTextSelectType(
							_mouseSelectType,
							_mouseTextAnchor)));
				updateDragSelection(nullptr, nullptr, false);
			} else {
				auto selectingDown = (itemTop(_mouseActionItem) < itemTop(item)) || (_mouseActionItem == item && _dragStartPosition.y() < m.y());
				auto dragSelFrom = viewByItem(_mouseActionItem);
				auto dragSelTo = view;
				// Maybe exclude dragSelFrom.
				if (dragSelFrom->pointState(_dragStartPosition) == PointState::Outside) {
					if (selectingDown) {
						if (_dragStartPosition.y() >= dragSelFrom->height() - dragSelFrom->marginBottom() || ((view == dragSelFrom) && (m.y() < _dragStartPosition.y() + QApplication::startDragDistance() || m.y() < dragSelFrom->marginTop()))) {
							dragSelFrom = (dragSelFrom != dragSelTo)
								? nextItem(dragSelFrom)
								: nullptr;
						}
					} else {
						if (_dragStartPosition.y() < dragSelFrom->marginTop() || ((view == dragSelFrom) && (m.y() >= _dragStartPosition.y() - QApplication::startDragDistance() || m.y() >= dragSelFrom->height() - dragSelFrom->marginBottom()))) {
							dragSelFrom = (dragSelFrom != dragSelTo)
								? prevItem(dragSelFrom)
								: nullptr;
						}
					}
				}
				if (_mouseActionItem != item) { // maybe exclude dragSelTo
					if (selectingDown) {
						if (m.y() < dragSelTo->marginTop()) {
							dragSelTo = (dragSelFrom != dragSelTo)
								? prevItem(dragSelTo)
								: nullptr;
						}
					} else {
						if (m.y() >= dragSelTo->height() - dragSelTo->marginBottom()) {
							dragSelTo = (dragSelFrom != dragSelTo)
								? nextItem(dragSelTo)
								: nullptr;
						}
					}
				}
				auto dragSelecting = false;
				auto dragFirstAffected = dragSelFrom;
				while (dragFirstAffected
					&& !dragFirstAffected->data()->canBeSelected()) {
					dragFirstAffected = (dragFirstAffected != dragSelTo)
						? (selectingDown
							? nextItem(dragFirstAffected)
							: prevItem(dragFirstAffected))
						: nullptr;
				}
				if (dragFirstAffected) {
					dragSelecting = !_selected.contains(dragFirstAffected->data());
				}
				updateDragSelection(dragSelFrom, dragSelTo, dragSelecting);
			}
		} else if (_mouseAction == MouseAction::Dragging) {
		}

		if (ClickHandler::getPressed()) {
			cur = style::cur_pointer;
		} else if ((_mouseAction == MouseAction::Selecting)
			&& hasSelectedText()) {
			if (!_dragSelFrom || !_dragSelTo) {
				cur = style::cur_text;
			}
		}
	}

	if (view && !ClickHandler::getPressed()) {
		view->updatePressed(m);
	}

	if (_mouseAction == MouseAction::Selecting) {
		_selectScroll.checkDeltaScroll(
			mousePos,
			_scroll->scrollTop(),
			_scroll->scrollTop() + _scroll->height());
	} else {
		updateDragSelection(nullptr, nullptr, false);
		_selectScroll.cancel();
	}

	if (_mouseAction == MouseAction::None && (lnkChanged || cur != _cursor)) {
		setCursor(_cursor = cur);
	}
}

void HistoryInner::updateDragSelection(Element *dragSelFrom, Element *dragSelTo, bool dragSelecting) {
	if (_dragSelFrom == dragSelFrom && _dragSelTo == dragSelTo && _dragSelecting == dragSelecting) {
		return;
	} else if (dragSelFrom && hasSelectRestriction()) {
		updateDragSelection(nullptr, nullptr, false);
		return;
	}
	_dragSelFrom = dragSelFrom;
	_dragSelTo = dragSelTo;
	int32 fromy = itemTop(_dragSelFrom), toy = itemTop(_dragSelTo);
	if (fromy >= 0 && toy >= 0 && fromy > toy) {
		std::swap(_dragSelFrom, _dragSelTo);
	}
	_dragSelecting = dragSelecting;
	if (!_wasSelectedText && _dragSelFrom && _dragSelTo && _dragSelecting) {
		_wasSelectedText = true;
		setFocus();
	}
	update();
}

int HistoryInner::historyHeight() const {
	int result = 0;
	if (_history->isEmpty()) {
		result += _migrated ? _migrated->height() : 0;
	} else {
		result += _history->height() - _historySkipHeight + (_migrated ? _migrated->height() : 0);
	}
	return result;
}

int HistoryInner::historyScrollTop() const {
	auto htop = historyTop();
	auto mtop = migratedTop();
	if (htop >= 0 && _history->scrollTopItem) {
		return htop + _history->scrollTopItem->block()->y() + _history->scrollTopItem->y() + _history->scrollTopOffset;
	}
	if (mtop >= 0 && _migrated->scrollTopItem) {
		return mtop + _migrated->scrollTopItem->block()->y() + _migrated->scrollTopItem->y() + _migrated->scrollTopOffset;
	}
	return ScrollMax;
}

int HistoryInner::migratedTop() const {
	return (_migrated && !_migrated->isEmpty()) ? _historyMarginTop : -1;
}

int HistoryInner::historyTop() const {
	int mig = migratedTop();
	return !_history->isEmpty()
		? (mig >= 0
			? (mig + _migrated->height() - _historySkipHeight)
			: _historyMarginTop)
		: -1;
}

int HistoryInner::historyDrawTop() const {
	auto top = historyTop();
	return (top >= 0) ? (top + _historySkipHeight) : -1;
}

void HistoryInner::setChooseReportReason(Data::ReportInput reportInput) {
	_chooseForReportReason = reportInput;
}

void HistoryInner::clearChooseReportReason() {
	_chooseForReportReason = std::nullopt;
}

auto HistoryInner::viewByItem(const HistoryItem *item) const -> Element* {
	return !item
		? nullptr
		: (_aboutView && _aboutView->item() == item)
		? _aboutView->view()
		: item->mainView();
}

// -1 if should not be visible, -2 if bad history()
int HistoryInner::itemTop(const HistoryItem *item) const {
	return item ? itemTop(viewByItem(item)) : -2;
}

int HistoryInner::itemTop(const Element *view) const {
	if (!view) {
		return -1;
	} else if (_aboutView && view == _aboutView->view()) {
		return _aboutView->top;
	} else if (view->data()->mainView() != view) {
		return -1;
	}

	const auto top = (view->history() == _history)
		? historyTop()
		: (view->history() == _migrated
			? migratedTop()
			: -2);
	return (top < 0) ? top : (top + view->y() + view->block()->y());
}

bool HistoryInner::scrollToElementLocalY(
		not_null<const Element*> view,
		int localTop) {
	const auto top = itemTop(view);
	if (top < 0) {
		return false;
	}
	const auto wanted = _scroll->computeScrollToY(top + localTop, -1);
	if (wanted == _scroll->scrollTop()) {
		return true;
	}
	_widget->animatedScrollToY(wanted, view->data());
	return true;
}

auto HistoryInner::findViewForPinnedTracking(int top) const
-> std::pair<Element*, int> {
	const auto normalTop = historyTop();
	const auto oldTop = migratedTop();
	const auto fromHistory = [&](not_null<History*> history, int historyTop)
	-> std::pair<Element*, int> {
		auto [view, offset] = history->findItemAndOffset(top - historyTop);
		while (view && !view->data()->isRegular()) {
			offset -= view->height();
			view = view->nextInBlocks();
		}
		return { view, offset };
	};
	if (normalTop >= 0 && (oldTop < 0 || top >= normalTop)) {
		return fromHistory(_history, normalTop);
	} else if (oldTop >= 0) {
		auto [view, offset] = fromHistory(_migrated, oldTop);
		if (!view && normalTop >= 0) {
			return fromHistory(_history, normalTop);
		}
		return { view, offset };
	}
	return { nullptr, 0 };
}

void HistoryInner::refreshAboutView(bool force) {
	const auto refresh = [&] {
		if (force) {
			_aboutView = nullptr;
		}
		if (!_aboutView) {
			_aboutView = std::make_unique<HistoryView::AboutView>(
				_history,
				_history->delegateMixin()->delegate());
			_aboutView->refreshRequests() | rpl::on_next([=] {
				updateBotInfo();
			}, _aboutView->lifetime());
			_aboutView->destroyRequests() | rpl::on_next([=] {
				crl::on_main(this, [=] {
					refreshAboutView(true);
					update();
				});
			}, _aboutView->lifetime());
			_aboutView->sendIntroSticker() | rpl::start_to_stream(
				_sendIntroSticker,
				_aboutView->lifetime());
		}
	};
	if (const auto user = _peer->asUser()) {
		if (const auto info = user->botInfo.get()) {
			refresh();
			if (!info->inited) {
				session().api().requestFullPeer(user);
			}
		} else if (!user->isContact()
			&& !user->phoneCountryCode().isEmpty()) {
			refresh();
		} else if (!historyHeight()) {
			if (user->starsPerMessage() > 0
				|| (user->requiresPremiumToWrite()
					&& !user->session().premium())
				|| user->isFullLoaded()) {
				refresh();
			} else {
				if (force && _aboutView) {
					_aboutView = nullptr;
					updateSize();
				}
				session().api().requestFullPeer(user);
			}
		}
	} else if (const auto monoforum = _peer->asChannel()) {
		if (monoforum->isMonoforum() && !monoforum->amMonoforumAdmin()) {
			refresh();
		}
	}
}

void HistoryInner::notifyMigrateUpdated() {
	const auto migrated = _history->migrateFrom();
	if (_migrated != migrated) {
		if (_migrated) {
			_migrated->delegateMixin()->setCurrent(nullptr);
		}
		_migrated = migrated;
		if (_migrated) {
			_migrated->delegateMixin()->setCurrent(this);
			_migrated->translateTo(_history->translatedTo());
		}
	}
}

void HistoryInner::applyDragSelection() {
	if (!hasSelectRestriction()) {
		applyDragSelection(&_selected);
	}
}

bool HistoryInner::isSelected(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item) const {
	return toItems->contains(item);
}

bool HistoryInner::isSelectedGroup(
		not_null<SelectedItems*> toItems,
		not_null<const Data::Group*> group) const {
	for (const auto &other : group->items) {
		if (!isSelected(toItems, other)) {
			return false;
		}
	}
	return true;
}

bool HistoryInner::isSelectedAsGroup(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item) const {
	if (const auto group = session().data().groups().find(item)) {
		return isSelectedGroup(toItems, group);
	}
	return isSelected(toItems, item);
}

bool HistoryInner::goodForSelection(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item,
		int &totalCount) const {
	if (!item->canBeSelected()) {
		return false;
	} else if (toItems->find(item) == toItems->end()) {
		++totalCount;
	}
	return true;
}

void HistoryInner::addToSelection(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item) const {
	toItems->emplace(item);
}

void HistoryInner::removeFromSelection(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item) const {
	toItems->remove(item);
}

void HistoryInner::changeSelection(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item,
		SelectAction action) const {
	if (action == SelectAction::Invert) {
		action = isSelected(toItems, item)
			? SelectAction::Deselect
			: SelectAction::Select;
	}
	auto total = int(toItems->size());
	const auto add = (action == SelectAction::Select);
	if (add
		&& goodForSelection(toItems, item, total)
		&& total <= MaxSelectedItems) {
		addToSelection(toItems, item);
	} else {
		removeFromSelection(toItems, item);
	}
}

void HistoryInner::changeSelectionAsGroup(
		not_null<SelectedItems*> toItems,
		not_null<HistoryItem*> item,
		SelectAction action) const {
	const auto group = session().data().groups().find(item);
	if (!group) {
		return changeSelection(toItems, item, action);
	}
	if (action == SelectAction::Invert) {
		action = isSelectedAsGroup(toItems, item)
			? SelectAction::Deselect
			: SelectAction::Select;
	}
	auto total = int(toItems->size());
	const auto canSelect = [&] {
		for (const auto &other : group->items) {
			if (!goodForSelection(toItems, other, total)) {
				return false;
			}
		}
		return (total <= MaxSelectedItems);
	}();
	if (action == SelectAction::Select && canSelect) {
		for (const auto &other : group->items) {
			addToSelection(toItems, other);
		}
	} else {
		for (const auto &other : group->items) {
			removeFromSelection(toItems, other);
		}
	}
}

void HistoryInner::setAccessibilityFocusedItem(
		int index,
		HistoryItem *item) {
	if (_accessibilityFocusedIndex == index
		&& _accessibilityFocusedItem == item) {
		return;
	}
	const auto nextDate = item ? ItemDateTime(item).date() : QDate();
	_accessibilityDateChangedOnFocus = nextDate.isValid()
		&& _accessibilityLastItemDate.isValid()
		&& (nextDate != _accessibilityLastItemDate);
	if (nextDate.isValid()) {
		_accessibilityLastItemDate = nextDate;
	}
	_accessibilityFocusedIndex = index;
	_accessibilityFocusedItem = item;
	_accessibilitySubItemIndex = -1;
	announceAccessibilityFocus(index);
}

void HistoryInner::announceAccessibilityFocus(int index) {
	if (index < 0) {
		return;
	}
	accessibilityChildNameChanged(index);
	accessibilityChildFocused(index);
}

void HistoryInner::resolvePendingAccessibilityJump() {
	if (_pendingAccessibilityJump == PendingAccessibilityJump::None) {
		return;
	}
	if (!hasFocus() || crl::now() > _pendingAccessibilityJumpDeadline) {
		_pendingAccessibilityJump = PendingAccessibilityJump::None;
		return;
	}
	const auto count = accessibilityChildCount();
	if (count <= 0) {
		return;
	}
	const auto target = (_pendingAccessibilityJump == PendingAccessibilityJump::Top)
		? 0
		: (count - 1);
	const auto r = accessibleRowAt(target);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	const auto item = (r && (r->kind == Kind::Message || r->kind == Kind::GroupPart))
		? r->item.get()
		: nullptr;
	const auto rect = accessibilityChildRect(target);
	if (!rect.isEmpty()) {
		if (rect.top() < _visibleAreaTop) {
			_scroll->scrollToY(rect.top());
		} else if (rect.bottom() > _visibleAreaBottom) {
			_scroll->scrollToY(
				rect.bottom() - (_visibleAreaBottom - _visibleAreaTop));
		}
	}
	if (_accessibilityFocusedIndex != target
		|| _accessibilityFocusedItem != item) {
		setAccessibilityFocusedItem(target, item);
	}
}

void HistoryInner::toggleMessageSelection() {
	changeAccessibilitySelection(
		_accessibilityFocusedIndex,
		SelectAction::Invert);
}

void HistoryInner::changeAccessibilitySelection(
		int index,
		SelectAction action) {
	const auto r = accessibleRowAt(index);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (!r || (r->kind != Kind::Message && r->kind != Kind::GroupPart)) {
		return;
	}
	const auto item = r->item;
	const auto isPart = (r->kind == Kind::GroupPart);
	const auto wasSelected = isPart
		? _selected.contains(item)
		: isSelectedAsGroup(&_selected, item);
	const auto selecting = (action == SelectAction::Select)
		|| ((action == SelectAction::Invert) && !wasSelected);
	if (selecting && hasSelectRestriction()) {
		return;
	}
	const auto sizeBefore = _selected.size();
	if (isPart) {
		changeSelection(&_selected, item, action);
	} else {
		changeSelectionAsGroup(&_selected, item, action);
	}
	if (_selected.size() == sizeBefore) {
		return;
	}
	clearTextSelection();
	repaintItem(item);
	_widget->updateTopBarSelection();
	accessibilityChildSelectionChanged(index);
	accessibilityChildNameChanged(index);
	const auto nowSelected = isPart
		? _selected.contains(item)
		: isSelectedAsGroup(&_selected, item);
	Window::AnnounceAccessibleAlert(nowSelected
		? tr::lng_sr_selected(tr::now)
		: tr::lng_sr_unselected(tr::now));
}

void HistoryInner::extendAccessibilitySelection(
		int oldIndex,
		int newIndex) {
	const auto itemAt = [&](int index) -> HistoryItem* {
		const auto r = accessibleRowAt(index);
		using Kind = HistoryView::AccessibleHistoryRow::Kind;
		return (r && (r->kind == Kind::Message || r->kind == Kind::GroupPart))
			? r->item.get()
			: nullptr;
	};
	if (oldIndex < 0) {
		_accessibilitySelectionAnchor = itemAt(newIndex);
		changeAccessibilitySelection(newIndex, SelectAction::Select);
		return;
	}
	auto anchorIndex = -1;
	if (_accessibilitySelectionAnchor && hasSelectedItems()) {
		const auto &rows = accessibleRows();
		using Kind = HistoryView::AccessibleHistoryRow::Kind;
		for (auto i = 0, n = int(rows.size()); i != n; ++i) {
			if ((rows[i].kind == Kind::Message
					|| rows[i].kind == Kind::GroupPart)
				&& rows[i].item.get() == _accessibilitySelectionAnchor) {
				anchorIndex = i;
				break;
			}
		}
	}
	if (anchorIndex < 0) {
		_accessibilitySelectionAnchor = itemAt(oldIndex);
		if (!_accessibilitySelectionAnchor) {
			_accessibilitySelectionAnchor = itemAt(newIndex);
		}
		anchorIndex = oldIndex;
	}
	const auto growing = std::abs(newIndex - anchorIndex)
		> std::abs(oldIndex - anchorIndex);
	if (growing) {
		if (oldIndex == anchorIndex) {
			changeAccessibilitySelection(
				oldIndex,
				SelectAction::Select);
		}
		changeAccessibilitySelection(newIndex, SelectAction::Select);
	} else {
		changeAccessibilitySelection(oldIndex, SelectAction::Deselect);
	}
}

void HistoryInner::playPauseFocusedMedia() {
	const auto r = accessibleRowAt(_accessibilityFocusedIndex);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (!r || (r->kind != Kind::Message && r->kind != Kind::GroupPart)) {
		return;
	}
	const auto item = r->item;
	if (r->kind == Kind::GroupPart) {
		if (const auto media = item->media()) {
			if (const auto document = media->document()) {
				if (document->isVoiceMessage()
					|| document->isSong()
					|| document->isAudioFile()
					|| document->isVideoMessage()) {
					elementOpenDocument(document, item->fullId(), false);
					return;
				}
			}
		}
		if (const auto viewMedia = r->view->media()) {
			if (const auto link = viewMedia->accessibleGroupPartLink(
					r->groupPartIndex)) {
				auto context = prepareClickHandlerContext(item->fullId());
				ActivateClickHandler(
					window(),
					link,
					{ Qt::LeftButton, QVariant::fromValue(std::move(context)) });
				return;
			}
		}
	}
	if (const auto media = item->media()) {
		if (const auto document = media->document()) {
			if (!document->sticker()) {
				// Go the same way as a mouse click on the media, so that
				// the playlist gets the same context (e.g. is not scoped
				// to a single topic when the whole forum is shown).
				elementOpenDocument(document, item->fullId(), false);
			}
		} else if (const auto photo = media->photo()) {
			elementOpenPhoto(photo, item->fullId());
		}
	}
}

void HistoryInner::forwardItem(FullMsgId itemId) {
	Window::ShowForwardMessagesBox(_controller, { 1, itemId });
}

void HistoryInner::forwardAsGroup(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		Window::ShowForwardMessagesBox(
			_controller,
			session().data().itemOrItsGroup(item));
	}
}

void HistoryInner::deleteItem(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		deleteItem(item);
	}
}

void HistoryInner::deleteItem(not_null<HistoryItem*> item) {
	if (item->isUploading()) {
		_controller->cancelUploadLayer(item);
		return;
	}
	const auto list = HistoryItemsList{ item };
	if (CanCreateModerateMessagesBox(list)) {
		const auto opt = DefaultModerateMessagesBoxOptions();
		_controller->show(Box(
			CreateModerateMessagesBox,
			ModerateMessagesBoxEntry{ .items = list },
			nullptr,
			opt));
	} else {
		_controller->show(Box<DeleteMessagesBox>(item));
	}
}

bool HistoryInner::hasPendingResizedItems() const {
	return _history->hasPendingResizedItems()
		|| (_migrated && _migrated->hasPendingResizedItems());
}

void HistoryInner::deleteAsGroup(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		const auto group = session().data().groups().find(item);
		if (!group) {
			return deleteItem(item);
		} else if (CanCreateModerateMessagesBox(group->items)) {
			_controller->show(Box(
				CreateModerateMessagesBox,
				ModerateMessagesBoxEntry{ .items = group->items },
				nullptr,
				ModerateMessagesBoxOptions{}));
		} else {
			_controller->show(Box<DeleteMessagesBox>(
				&session(),
				session().data().itemsToIds(group->items)));
		}
	}
}

void HistoryInner::reportItem(FullMsgId itemId) {
	ShowReportMessageBox(_controller->uiShow(), _peer, { itemId.msg }, {});
}

void HistoryInner::reportAsGroup(FullMsgId itemId) {
	if (const auto item = session().data().message(itemId)) {
		const auto group = session().data().groups().find(item);
		const auto ids = group
			? (ranges::views::all(
				group->items
			) | ranges::views::transform([](const auto &i) {
				return i->fullId().msg;
			}) | ranges::to_vector)
			: std::vector<MsgId>{ 1, itemId.msg };
		ShowReportMessageBox(_controller->uiShow(), _peer, ids, {});
	}
}

void HistoryInner::blockSenderItem(FullMsgId itemId) {
	if ([[maybe_unused]] const auto item = session().data().message(itemId)) {
		_controller->show(Box(
			Window::BlockSenderFromRepliesBox,
			_controller,
			itemId));
	}
}

void HistoryInner::blockSenderAsGroup(FullMsgId itemId) {
	blockSenderItem(itemId);
}

void HistoryInner::addSelectionRange(
		not_null<SelectedItems*> toItems,
		not_null<History*> history,
		int fromblock,
		int fromitem,
		int toblock,
		int toitem) const {
	if (fromblock >= 0 && fromitem >= 0 && toblock >= 0 && toitem >= 0) {
		for (; fromblock <= toblock; ++fromblock) {
			auto block = history->blocks[fromblock].get();
			for (int cnt = (fromblock < toblock) ? block->messages.size() : (toitem + 1); fromitem < cnt; ++fromitem) {
				auto item = block->messages[fromitem]->data();
				changeSelectionAsGroup(toItems, item, SelectAction::Select);
			}
			if (toItems->size() >= MaxSelectedItems) break;
			fromitem = 0;
		}
	}
}

void HistoryInner::applyDragSelection(
		not_null<SelectedItems*> toItems) const {
	const auto selfromy = itemTop(_dragSelFrom);
	const auto seltoy = [&] {
		auto result = itemTop(_dragSelTo);
		return (result < 0) ? result : (result + _dragSelTo->height());
	}();
	if (selfromy < 0 || seltoy < 0) {
		return;
	}

	const auto botAboutView = _aboutView ? _aboutView->view() : nullptr;
	if (_dragSelecting) {
		auto fromblock = (_dragSelFrom != botAboutView)
			? _dragSelFrom->block()->indexInHistory()
			: _history->blocks.empty()
			? -1
			: 0;
		auto fromitem = (_dragSelFrom != botAboutView)
			? _dragSelFrom->indexInBlock()
			: (_history->blocks.empty()
				|| _history->blocks[0]->messages.empty())
			? -1
			: 0;
		auto toblock = (_dragSelTo != botAboutView)
			? _dragSelTo->block()->indexInHistory()
			: _history->blocks.empty()
			? -1
			: 0;
		auto toitem = (_dragSelTo != botAboutView)
			? _dragSelTo->indexInBlock()
			: (_history->blocks.empty()
				|| _history->blocks[0]->messages.empty())
			? -1
			: 0;
		if (_migrated) {
			if (_dragSelFrom->history() == _migrated) {
				if (_dragSelTo->history() == _migrated) {
					addSelectionRange(toItems, _migrated, fromblock, fromitem, toblock, toitem);
					toblock = -1;
					toitem = -1;
				} else {
					addSelectionRange(toItems, _migrated, fromblock, fromitem, _migrated->blocks.size() - 1, _migrated->blocks.back()->messages.size() - 1);
				}
				fromblock = 0;
				fromitem = 0;
			} else if (_dragSelTo->history() == _migrated) { // wtf
				toblock = -1;
				toitem = -1;
			}
		}
		addSelectionRange(toItems, _history, fromblock, fromitem, toblock, toitem);
	} else {
		auto toRemove = std::vector<not_null<HistoryItem*>>();
		for (const auto &item : *toItems) {
			auto iy = itemTop(item);
			if (iy < -1) {
				toRemove.emplace_back(item);
			} else if (iy >= 0 && iy >= selfromy && iy < seltoy) {
				toRemove.emplace_back(item);
			}
		}
		for (const auto &item : toRemove) {
			changeSelectionAsGroup(toItems, item, SelectAction::Deselect);
		}
	}
}

QString HistoryInner::tooltipText() const {
	if (_mouseCursorState == CursorState::Date
		&& _mouseAction == MouseAction::None) {
		if (const auto view = Element::Hovered()) {
			return HistoryView::DateTooltipText(view);
		}
	}
	if (_mouseCursorState == CursorState::Forwarded
		&& _mouseAction == MouseAction::None) {
		if (const auto view = Element::Moused()) {
			if (const auto forwarded = view->data()->Get<HistoryMessageForwarded>()) {
				return forwarded->text.toString();
			}
		}
	}
	if (const auto lnk = ClickHandler::getActive()) {
		using namespace HistoryView::Reactions;
		const auto count = ReactionCountOfLink(_dragStateItem, lnk);
		if (count.count && count.shortened) {
			return Lang::FormatCountDecimal(count.count);
		}
		if (const auto text = lnk->tooltip(); !text.isEmpty()) {
			return text;
		}
	}
	if (const auto view = Element::Moused()) {
		if (_mouseCursorState == CursorState::FromPhoto) {
			if (const auto from = view->data()->displayFrom()) {
				return from->name();
			}
		}
		StateRequest request;
		const auto local = mapFromGlobal(_mousePosition);
		const auto point = _widget->clampMousePosition(local);
		request.flags |= Ui::Text::StateRequest::Flag::LookupCustomTooltip;
		const auto state = view->textState(
			mapPointToItem(point, view),
			request);
		return state.customTooltipText;
	}
	return QString();
}

QPoint HistoryInner::tooltipPos() const {
	return _mousePosition;
}

bool HistoryInner::tooltipWindowActive() const {
	return Ui::AppInFocus() && Ui::InFocusChain(window());
}

void HistoryInner::onParentGeometryChanged() {
	auto mousePos = QCursor::pos();
	auto mouseOver = _widget->rect().contains(_widget->mapFromGlobal(mousePos));
	auto needToUpdate = (_mouseAction != MouseAction::None || _touchScroll || mouseOver);
	if (needToUpdate) {
		mouseActionUpdate(mousePos);
	}
}

bool HistoryInner::consumeScrollAction(QPoint delta, Qt::ScrollPhase phase) {
	const auto horizontal = (std::abs(delta.x()) > std::abs(delta.y()));
	if (((phase == Qt::NoScrollPhase) && !horizontal)
		|| !_acceptsHorizontalScroll
		|| !Element::Moused()) {
		return false;
	}
	const auto position = mapPointToItem(
		mapFromGlobal(_mousePosition),
		Element::Moused());
	return Element::Moused()->consumeHorizontalScroll(
		position,
		delta.x(),
		phase);
}

Fn<HistoryView::ElementDelegate*()> HistoryInner::elementDelegateFactory(
		FullMsgId itemId) const {
	const auto weak = base::make_weak(_controller);
	return [=]() -> HistoryView::ElementDelegate* {
		if (const auto strong = weak.get()) {
			const auto &data = strong->session().data();
			if (const auto item = data.message(itemId)) {
				const auto history = item->history();
				return history->delegateMixin()->delegate();
			}
		}
		return nullptr;
	};
}

ClickHandlerContext HistoryInner::prepareClickHandlerContext(
		FullMsgId itemId) const {
	return ClickHandlerContext{
		.itemId = itemId,
		.elementDelegate = elementDelegateFactory(itemId),
		.sessionWindow = base::make_weak(_controller),
	};
}

ClickContext HistoryInner::prepareClickContext(
		Qt::MouseButton button,
		FullMsgId itemId) const {
	return {
		button,
		QVariant::fromValue(prepareClickHandlerContext(itemId)),
	};
}

auto HistoryInner::sendIntroSticker() const
-> rpl::producer<not_null<DocumentData*>> {
	return _sendIntroSticker.events();
}

auto HistoryInner::DelegateMixin()
-> std::unique_ptr<HistoryMainElementDelegateMixin> {
	return std::make_unique<HistoryMainElementDelegate>();
}

bool CanSendReply(not_null<const HistoryItem*> item) {
	if (item->isEphemeral() && !CanReplyToEphemeral(item)) {
		return false;
	}
	const auto peer = item->history()->peer;
	if (const auto topic = item->topic()) {
		return Data::CanSendAnything(topic);
	} else if (!Data::CanSendAnything(peer)) {
		return false;
	} else if (const auto channel = peer->asChannel()) {
		if (const auto sublist = item->savedSublist()) {
			return (sublist->sublistPeer() != peer);
		}
		return channel->amIn();
	}
	return true;
}

// Accessibility.

auto HistoryInner::accessibleElements() const
-> const std::vector<HistoryView::Element*> & {
	// Accessibility asks about each row separately, several times per row,
	// and every answer needs this list, so building it on each call made
	// reading a long history quadratic. Keep it until the rows change.
	if (_accessibleElements) {
		return *_accessibleElements;
	}
	auto &result = _accessibleElements.emplace();
	const auto gather = [&](not_null<History*> history) {
		for (const auto &block : history->blocks) {
			for (const auto &message : block->messages) {
				if (!message->isHidden()) {
					result.push_back(message.get());
				}
			}
		}
	};
	if (_migrated) {
		gather(_migrated);
	}
	gather(_history);
	return result;
}

auto HistoryInner::accessibleRows() const
-> const std::vector<HistoryView::AccessibleHistoryRow> & {
	if (_accessibleRows) {
		return *_accessibleRows;
	}
	auto *barElement = _history->unreadBar();
	if (!barElement && _migrated) {
		barElement = _migrated->unreadBar();
	}
	_accessibleRows = HistoryView::BuildAccessibleHistoryRows(
		accessibleElements(),
		barElement,
		Core::App().settings().groupedMediaIndividual());
	return *_accessibleRows;
}

auto HistoryInner::accessibleRowAt(int index) const
-> const HistoryView::AccessibleHistoryRow * {
	const auto &rows = accessibleRows();
	return (index >= 0 && index < int(rows.size()))
		? &rows[index]
		: nullptr;
}

void HistoryInner::invalidateAccessibleElements() {
	_accessibleElements = std::nullopt;
	_accessibleRows = std::nullopt;
	_accessibilityUnreadBar = nullptr;
	_activeColumnsView = nullptr;
	_activeInteractiveView = nullptr;
	_activeInteractiveItem = nullptr;
}

int HistoryInner::accessibilityUnreadBarIndex() const {
	auto *barElement = _history->unreadBar();
	if (!barElement && _migrated) {
		barElement = _migrated->unreadBar();
	}
	if (!barElement) {
		return -1;
	}
	const auto &rows = accessibleRows();
	if (_accessibilityUnreadBar != barElement) {
		_accessibilityUnreadBar = barElement;
		_accessibilityUnreadBarIndex = -1;
		using Kind = HistoryView::AccessibleHistoryRow::Kind;
		for (auto i = 0, count = int(rows.size()); i < count; ++i) {
			if (rows[i].kind == Kind::UnreadBar) {
				_accessibilityUnreadBarIndex = i;
				break;
			}
		}
	}
	return _accessibilityUnreadBarIndex;
}

int HistoryInner::accessibilityChildCount() const {
	return int(accessibleRows().size());
}

QString HistoryInner::accessibilityChildName(int index) const {
	const auto r = accessibleRowAt(index);
	if (!r) {
		return {};
	}
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (r->kind == Kind::UnreadBar) {
		auto *barElement = _history->unreadBar();
		if (!barElement && _migrated) {
			barElement = _migrated->unreadBar();
		}
		return barElement
			? HistoryView::UnreadBarAccessibilityName(barElement)
			: tr::lng_unread_bar_some(tr::now);
	} else if (r->kind == Kind::DateHeader) {
		return HistoryView::DateHeaderAccessibilityName(r->view);
	}
	HistoryView::MessageAccessibilityOptions opts;
	opts.selected = _selected.contains(r->item);
	opts.includeDate = r->view->Has<HistoryView::DateBadge>()
		|| (index == _accessibilityFocusedIndex && _accessibilityDateChangedOnFocus);
	if (r->kind == Kind::Message
		&& !Core::App().settings().groupedMediaIndividual()) {
		if (const auto viewMedia = r->view->media()) {
			const auto count = viewMedia->accessibleGroupPartsCount();
			if (count > 1) {
				opts.groupedSummary = true;
				opts.groupedCount = count;
				const auto doc = r->item->media()
					? r->item->media()->document()
					: nullptr;
				opts.groupedPlaylist = doc
					&& !doc->isVideoFile()
					&& !doc->isAnimation();
			}
		}
	}
	return HistoryView::MessageAccessibilityName(
		r->view,
		r->item,
		_history,
		opts);
}

Ui::AccessibilityState HistoryInner::accessibilityState() const {
	return {
		.extSelectable = true,
		.multiSelectable = true,
	};
}

QAccessible::State HistoryInner::accessibilityChildState(int index) const {
	QAccessible::State state;
	state.focusable = true;
	const auto r = accessibleRowAt(index);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (r && (r->kind == Kind::Message || r->kind == Kind::GroupPart)) {
		state.selectable = true;
		if (_selected.contains(r->item)) {
			state.selected = true;
		}
	}
	if (index == _accessibilityFocusedIndex && _accessibilitySubItemIndex < 0) {
		state.focused = true;
		state.active = true;
	}
	return state;
}

QAccessible::Role HistoryInner::accessibilityChildRole() const {
	return QAccessible::Role::ListItem;
}

QAccessible::Role HistoryInner::accessibilityChildRoleAt(int index) const {
	const auto r = accessibleRowAt(index);
	if (!r) {
		return accessibilityChildRole();
	}
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (r->kind == Kind::UnreadBar) {
		return QAccessible::Role::Separator;
	} else if (r->kind == Kind::DateHeader) {
		return QAccessible::Role::Heading;
	}
	return accessibilityChildRole();
}

QRect HistoryInner::accessibilityChildRect(int index) const {
	const auto r = accessibleRowAt(index);
	if (!r) {
		return QRect();
	}
	const auto top = itemTop(r->view);
	if (top < 0) {
		return QRect();
	}
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	auto *barElement = _history->unreadBar();
	if (!barElement && _migrated) {
		barElement = _migrated->unreadBar();
	}
	if (r->kind == Kind::UnreadBar) {
		return QRect(
			0,
			top,
			width(),
			HistoryView::UnreadBar::height());
	} else if (r->kind == Kind::DateHeader) {
		const auto barShift = (barElement == r->view.get())
			? HistoryView::UnreadBar::height()
			: 0;
		return QRect(
			0,
			top + barShift,
			width(),
			std::max(r->view->displayedDateHeight(), 1));
	} else if (r->kind == Kind::GroupPart) {
		if (const auto media = r->view->media()) {
			const auto partRect = media->groupItemRect(r->groupPartIndex);
			if (!partRect.isEmpty()) {
				return partRect.translated(
					r->view->innerGeometry().x(),
					top + r->view->innerGeometry().y());
			}
		}
	}
	if (barElement == r->view.get()) {
		const auto barHeight = HistoryView::UnreadBar::height();
		return QRect(0, top + barHeight, width(), r->view->height() - barHeight);
	}
	return QRect(0, top, width(), r->view->height());
}

int HistoryInner::accessibilityChildColumnCount(int row) const {
	return int(computeActiveColumns(row).size())
		+ int(computeInteractiveSubItems(row).size());
}

QAccessible::Role HistoryInner::accessibilityChildSubItemRole() const {
	return QAccessible::Cell;
}

QAccessible::Role HistoryInner::accessibilityChildSubItemRoleAt(
		int row,
		int column) const {
	const auto cols = int(computeActiveColumns(row).size());
	if (column < cols) {
		return QAccessible::Cell;
	}
	const auto &interactive = computeInteractiveSubItems(row);
	const auto sub = column - cols;
	if (sub >= 0 && sub < int(interactive.size())) {
		return interactive[sub].role;
	}
	return QAccessible::Cell;
}

QAccessible::State HistoryInner::accessibilityChildSubItemState(
		int row,
		int column) const {
	QAccessible::State state;
	const auto cols = int(computeActiveColumns(row).size());
	if (column < cols) {
		return state;
	}
	const auto &interactive = computeInteractiveSubItems(row);
	const auto sub = column - cols;
	if (sub >= 0 && sub < int(interactive.size())) {
		state.focusable = true;
		if (row == _accessibilityFocusedIndex
			&& sub == _accessibilitySubItemIndex) {
			state.focused = true;
			state.active = true;
		}
		if (interactive[sub].checkable) {
			state.checkable = true;
			state.checked = interactive[sub].checked;
		}
	}
	return state;
}

QRect HistoryInner::accessibilityChildSubItemRect(
		int row,
		int column) const {
	const auto cols = int(computeActiveColumns(row).size());
	if (column < cols) {
		return QRect();
	}
	const auto &interactive = computeInteractiveSubItems(row);
	const auto sub = column - cols;
	if (sub < 0 || sub >= int(interactive.size())) {
		return QRect();
	}
	const auto r = accessibleRowAt(row);
	const auto viewRect = (r && r->kind == HistoryView::AccessibleHistoryRow::Kind::GroupPart)
		? [&] {
			const auto top = itemTop(r->view);
			return (top >= 0) ? QRect(0, top, width(), r->view->height()) : QRect();
		}()
		: accessibilityChildRect(row);
	return HistoryView::InteractiveSubItemWidgetRect(
		interactive[sub],
		viewRect);
}

QString HistoryInner::accessibilityChildSubItemName(
		int row,
		int column) const {
	const auto &active = computeActiveColumns(row);
	const auto cols = int(active.size());
	if (column >= 0 && column < cols) {
		return HistoryView::MessageSubItemLabel(active[column]);
	}
	const auto &interactive = computeInteractiveSubItems(row);
	const auto sub = column - cols;
	if (sub >= 0 && sub < int(interactive.size())) {
		return interactive[sub].name;
	}
	return {};
}

QString HistoryInner::accessibilityChildSubItemValue(
		int row,
		int column) const {
	const auto &active = computeActiveColumns(row);
	const auto cols = int(active.size());
	if (column < 0) {
		return {};
	}
	if (column < cols) {
		const auto view = accessibleElementAtRow(row);
		return view
			? HistoryView::MessageSubItemValue(view, _history, active[column])
			: QString();
	}
	const auto &interactive = computeInteractiveSubItems(row);
	const auto sub = column - cols;
	if (sub >= 0 && sub < int(interactive.size())) {
		return interactive[sub].value;
	}
	return {};
}

bool HistoryInner::accessibilityChildHasValue(int index) const {
	const auto r = accessibleRowAt(index);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	return r
		&& (r->kind == Kind::Message || r->kind == Kind::GroupPart)
		&& (HistoryView::TransferProgressPercent(r->item) >= 0);
}

double HistoryInner::accessibilityChildCurrentValue(int index) const {
	const auto r = accessibleRowAt(index);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (!r || (r->kind != Kind::Message && r->kind != Kind::GroupPart)) {
		return 0.;
	}
	return std::max(0, HistoryView::TransferProgressPercent(r->item));
}

bool HistoryInner::accessibilityChildSubItemHasValue(
		int row,
		int column) const {
	const auto &active = computeActiveColumns(row);
	if (column < 0
		|| column >= int(active.size())
		|| active[column] != HistoryView::MessageSubItem::Download) {
		return false;
	}
	const auto r = accessibleRowAt(row);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	return r
		&& (r->kind == Kind::Message || r->kind == Kind::GroupPart)
		&& (HistoryView::TransferProgressPercent(r->item) >= 0);
}

double HistoryInner::accessibilityChildSubItemCurrentValue(
		int row,
		int column) const {
	if (!accessibilityChildSubItemHasValue(row, column)) {
		return 0.;
	}
	const auto r = accessibleRowAt(row);
	return r ? std::max(0, HistoryView::TransferProgressPercent(r->item)) : 0.;
}

bool HistoryInner::accessibilityChildSubItemSupportsActions(
		int row,
		int column) const {
	const auto cols = int(computeActiveColumns(row).size());
	const auto &interactive = computeInteractiveSubItems(row);
	const auto sub = column - cols;
	return (sub >= 0 && sub < int(interactive.size()));
}

void HistoryInner::accessibilityChildSubItemSetFocus(
		quintptr identity,
		int column) {
	crl::on_main(this, [=] {
		const auto row = accessibilityChildIndexByIdentity(identity);
		if (row < 0) {
			return;
		}
		const auto cols = int(computeActiveColumns(row).size());
		setAccessibilitySubItemFocus(row, column - cols);
	});
}

void HistoryInner::accessibilityChildSubItemActivate(
		quintptr identity,
		int column) {
	crl::on_main(this, [=] {
		const auto row = accessibilityChildIndexByIdentity(identity);
		if (row < 0) {
			return;
		}
		const auto cols = int(computeActiveColumns(row).size());
		activateInteractiveSubItem(row, column - cols);
	});
}

HistoryView::Element *HistoryInner::accessibleElementAtRow(int row) const {
	const auto r = accessibleRowAt(row);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	return (r && (r->kind == Kind::Message || r->kind == Kind::GroupPart))
		? r->view.get()
		: nullptr;
}

auto HistoryInner::computeInteractiveSubItems(int row) const
-> const std::vector<HistoryView::InteractiveSubItem> & {
	const auto r = accessibleRowAt(row);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (!r || (r->kind != Kind::Message && r->kind != Kind::GroupPart)) {
		_activeInteractiveSubItems.clear();
		_activeInteractiveView = nullptr;
		_activeInteractiveItem = nullptr;
		return _activeInteractiveSubItems;
	}
	if (_activeInteractiveView == r->view.get()
		&& _activeInteractiveItem == r->item.get()) {
		return _activeInteractiveSubItems;
	}
	_activeInteractiveView = r->view.get();
	_activeInteractiveItem = r->item.get();
	_activeInteractiveSubItems = HistoryView::CollectInteractiveSubItems(
		r->view,
		r->item,
		_history,
		r->groupPartIndex);
	return _activeInteractiveSubItems;
}

void HistoryInner::setAccessibilitySubItemFocus(int row, int subIndex) {
	const auto view = accessibleElementAtRow(row);
	if (!view) {
		return;
	}
	const auto &interactive = computeInteractiveSubItems(row);
	if (subIndex < 0 || subIndex >= int(interactive.size())) {
		return;
	}
	_accessibilityFocusedIndex = row;
	_accessibilityFocusedItem = view->data();
	_accessibilitySubItemIndex = subIndex;
	if (!hasFocus()) {
		setFocus();
	}
	const auto cols = int(computeActiveColumns(row).size());
	accessibilityChildSubItemFocused(row, cols + subIndex);
	const auto rect = accessibilityChildRect(row);
	if (!rect.isEmpty()) {
		if (rect.top() < _visibleAreaTop) {
			_scroll->scrollToY(rect.top());
		} else if (rect.bottom() > _visibleAreaBottom) {
			_scroll->scrollToY(
				rect.bottom() - (_visibleAreaBottom - _visibleAreaTop));
		}
	}
}

void HistoryInner::activateInteractiveSubItem(int row, int subIndex) {
	const auto view = accessibleElementAtRow(row);
	if (!view) {
		return;
	}
	const auto &interactive = computeInteractiveSubItems(row);
	if (subIndex < 0 || subIndex >= int(interactive.size())) {
		return;
	}
	const auto subItem = interactive[subIndex];
	if (!subItem.link) {
		return;
	}
	const auto item = view->data();
	const auto itemId = item->fullId();
	FullMsgId jumpTargetId;
	if (subItem.kind == HistoryView::InteractiveSubItem::Kind::Reply) {
		if (const auto reply = item->Get<HistoryMessageReply>()) {
			if (const auto resolved = reply->resolvedMessage.get()) {
				if (resolved->history() == _history) {
					jumpTargetId = resolved->fullId();
				}
			}
		}
	}
	auto context = prepareClickHandlerContext(itemId);
	ActivateClickHandler(
		window(),
		subItem.link,
		{ Qt::LeftButton, QVariant::fromValue(std::move(context)) });
	if (subItem.kind == HistoryView::InteractiveSubItem::Kind::Transcribe) {
		_activeInteractiveView = nullptr;
		_activeInteractiveItem = nullptr;
		accessibilityChildNameChanged(row);
		const auto cols = int(computeActiveColumns(row).size());
		if (const auto iface = QAccessible::queryAccessibleInterface(this)) {
			if (const auto rowIface = iface->child(row)) {
				if (const auto subIface = rowIface->child(cols + subIndex)) {
					QAccessibleEvent ev(subIface, QAccessible::NameChanged);
					QAccessible::updateAccessibility(&ev);
				}
			}
		}
		accessibilityChildSubItemFocused(row, cols + subIndex);
	}
	if (jumpTargetId) {
		InvokeQueued(this, [=] {
			const auto &rows = accessibleRows();
			using Kind = HistoryView::AccessibleHistoryRow::Kind;
			for (auto i = 0, n = int(rows.size()); i != n; ++i) {
				if ((rows[i].kind == Kind::Message
						|| rows[i].kind == Kind::GroupPart)
					&& rows[i].item->fullId() == jumpTargetId) {
					applyAccessibilityFocus(i, true);
					return;
				}
			}
		});
	}
}

auto HistoryInner::computeActiveColumns(int row) const
-> const std::vector<HistoryView::MessageSubItem> & {
	const auto r = accessibleRowAt(row);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (!r || (r->kind != Kind::Message && r->kind != Kind::GroupPart)) {
		_activeColumns.clear();
		_activeColumnsView = nullptr;
		return _activeColumns;
	}
	const auto view = r->view;
	if (_activeColumnsView == view) {
		return _activeColumns;
	}
	_activeColumnsView = view;
	_activeColumns = HistoryView::ActiveMessageSubItems(view, _history);
	return _activeColumns;
}

void HistoryInner::checkAnnounceFirstMessages() {
	if (_announceFirstMessages && hasFocus()) {
		InvokeQueued(this, [=] {
			if (_announceFirstMessages && hasFocus()) {
				announceAccessibilityFocusedChild();
			}
		});
	}
}

void HistoryInner::announceAccessibilityFocusedChild() {
	const auto count = accessibilityChildCount();
	if (count <= 0) {
		// One-shot for chats focused before their first messages arrived:
		// while the empty list holds focus, remember that the first
		// received slice (or the first live-added message in a genuinely
		// empty chat) should announce the focused message. Fired (queued)
		// from checkAnnounceFirstMessages and disarmed by any real
		// announcement below or in a later focus-in. Deliberately not
		// gated by the screen-reader-mode detector: it may still be false
		// during startup or for valid clients that are not on its
		// allowlist, while the deferred announcement is a no-op without
		// an accessibility client and never moves ordinary keyboard focus.
		_announceFirstMessages = true;
		return;
	}
	_announceFirstMessages = false;
	const auto &rows = accessibleRows();
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (_accessibilityFocusedItem) {
		auto found = -1;
		for (auto i = 0, n = int(rows.size()); i < n; ++i) {
			if ((rows[i].kind == Kind::Message || rows[i].kind == Kind::GroupPart)
				&& rows[i].item.get() == _accessibilityFocusedItem) {
				found = i;
				break;
			}
		}
		if (found >= 0 && found < count) {
			_accessibilityFocusedIndex = found;
			announceAccessibilityFocus(found);
			return;
		}
		_accessibilityFocusedItem = nullptr;
		_accessibilityFocusedIndex = -1;
	} else if (_accessibilityFocusedIndex >= 0) {
		const auto r = accessibleRowAt(_accessibilityFocusedIndex);
		if (!r
			|| (r->kind != Kind::UnreadBar && r->kind != Kind::DateHeader)) {
			_accessibilityFocusedIndex = accessibilityUnreadBarIndex();
		}
	}
	if (_accessibilityFocusedIndex >= 0
		&& _accessibilityFocusedIndex < count) {
		announceAccessibilityFocus(_accessibilityFocusedIndex);
		return;
	}
	const auto barIndex = accessibilityUnreadBarIndex();
	const auto index = (barIndex >= 0 && barIndex + 1 < count)
		? (barIndex + 1)
		: (count - 1);
	const auto r = accessibleRowAt(index);
	const auto item = (r && (r->kind == Kind::Message || r->kind == Kind::GroupPart))
		? r->item.get()
		: nullptr;
	setAccessibilityFocusedItem(index, item);
}

void HistoryInner::focusInEvent(QFocusEvent *e) {
	RpWidget::focusInEvent(e);

	InvokeQueued(this, [=] {
		if (hasFocus()) {
			announceAccessibilityFocusedChild();
		}
	});
}

bool HistoryInner::accessibilityChildSupportsActions(int index) const {
	// Every message row can be focused and activated and has a stable
	// identity below. Tying the opt-in to a valid identity keeps the
	// action interface off invalid indices and off the unread bar row,
	// which has no meaningful press action.
	return accessibilityChildIdentity(index) != 0;
}

quintptr HistoryInner::accessibilityChildIdentity(int index) const {
	const auto r = accessibleRowAt(index);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	if (!r || r->kind == Kind::UnreadBar) {
		return 0;
	}
	auto &map = (r->kind == Kind::DateHeader)
		? _accessibilityDateIdentities
		: _accessibilityIdentities;
	const auto i = map.find(r->item);
	if (i != map.end()) {
		return i->second;
	}
	const auto token = ++_accessibilityIdentityCounter;
	map.emplace(r->item, token);
	return token;
}

int HistoryInner::accessibilityChildIndexByIdentity(
		quintptr identity) const {
	if (!identity) {
		return -1;
	}
	const auto &rows = accessibleRows();
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	for (auto i = 0, n = int(rows.size()); i != n; ++i) {
		const auto &r = rows[i];
		if (r.kind == Kind::UnreadBar) {
			continue;
		}
		const auto &map = (r.kind == Kind::DateHeader)
			? _accessibilityDateIdentities
			: _accessibilityIdentities;
		const auto j = map.find(r.item);
		if (j != map.end() && j->second == identity) {
			return i;
		}
	}
	return -1;
}

void HistoryInner::applyAccessibilityFocus(
		int index,
		bool announceAlways) {
	const auto r = accessibleRowAt(index);
	using Kind = HistoryView::AccessibleHistoryRow::Kind;
	const auto item = (r && (r->kind == Kind::Message || r->kind == Kind::GroupPart))
		? r->item.get()
		: nullptr;
	const auto nextDate = item ? ItemDateTime(item).date() : QDate();
	_accessibilityDateChangedOnFocus = nextDate.isValid()
		&& _accessibilityLastItemDate.isValid()
		&& (nextDate != _accessibilityLastItemDate);
	if (nextDate.isValid()) {
		_accessibilityLastItemDate = nextDate;
	}
	const auto changed = (_accessibilityFocusedIndex != index)
		|| (_accessibilityFocusedItem != item);
	_accessibilitySelectionAnchor = nullptr;
	_accessibilityFocusedIndex = index;
	_accessibilityFocusedItem = item;
	_accessibilitySubItemIndex = -1;
	// Exactly one announcement: directly when the widget already has
	// focus, via focusInEvent when keyboard focus is being taken.
	if (hasFocus()) {
		if (changed || announceAlways) {
			announceAccessibilityFocus(index);
		}
	} else {
		setFocus();
	}
	const auto rect = accessibilityChildRect(index);
	if (!rect.isEmpty()) {
		if (rect.top() < _visibleAreaTop) {
			_scroll->scrollToY(rect.top());
		} else if (rect.bottom() > _visibleAreaBottom) {
			_scroll->scrollToY(rect.bottom()
				- (_visibleAreaBottom - _visibleAreaTop));
		}
	}
	if (_widget->markingMessagesRead() && item) {
		session().data().histories().readInboxTill(item);
	}
}

void HistoryInner::accessibilityChildSetFocus(quintptr identity) {
	// UIA invokes provider actions (SetFocus) on a background thread, so
	// hop to the main thread before touching any widget state. Resolve
	// the stable identity to its current index here (not on the
	// background thread) so a list mutation does not move focus to
	// another row.
	crl::on_main(this, [=] {
		// An explicit accessibility SetFocus is itself sufficient
		// authorization, so we do not gate it on the screen-reader-mode
		// detector: the UIA provider already reported success to the
		// caller, and the detector may still be false during startup or
		// for valid clients that are not on its allowlist.
		const auto index = accessibilityChildIndexByIdentity(identity);
		if (index < 0) {
			return;
		}
		applyAccessibilityFocus(index, true);
	});
}

void HistoryInner::accessibilityChildActivate(quintptr identity) {
	// A mouse click on a message body performs no action, so Invoke
	// mirrors the click and only takes the accessibility focus onto the
	// row. Same background-thread hop and identity resolution as
	// SetFocus above.
	crl::on_main(this, [=] {
		const auto index = accessibilityChildIndexByIdentity(identity);
		if (index < 0) {
			return;
		}
		applyAccessibilityFocus(index, true);
	});
}
