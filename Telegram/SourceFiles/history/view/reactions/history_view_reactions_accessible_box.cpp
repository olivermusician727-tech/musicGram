/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/view/reactions/history_view_reactions_accessible_box.h"

#include "api/api_who_reacted.h"
#include "base/event_filter.h"
#include "base/flat_set.h"
#include "data/data_document.h"
#include "data/data_message_reactions.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "mtproto/sender.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_accessible_announcer.h"
#include "window/window_session_controller.h"

#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

#include <QtGui/QKeyEvent>

namespace HistoryView::Reactions {
namespace {

constexpr auto kWhoReactedLimit = 100;

class AccessibleReactionButton final : public Ui::SettingsButton {
public:
	AccessibleReactionButton(
		QWidget *parent,
		const QString &displayText,
		QString accessibleName)
	: SettingsButton(
		parent,
		rpl::single(displayText),
		st::settingsButtonNoIcon)
	, _accessibleName(std::move(accessibleName)) {
		setFocusPolicy(Qt::StrongFocus);
	}

	QString accessibilityName() override {
		return _accessibleName.isEmpty()
			? SettingsButton::accessibilityName()
			: _accessibleName;
	}

private:
	QString _accessibleName;

};

struct FilterEntry {
	not_null<Ui::SettingsButton*> button;
	QString searchText;
	Fn<void()> activate;
};

void InstallListArrowNavigation(
		not_null<QWidget*> host,
		not_null<std::vector<FilterEntry>*> entries,
		Ui::InputField *searchField = nullptr) {
	base::install_event_filter(host, [=](not_null<QEvent*> e) {
		if (e->type() != QEvent::KeyPress) {
			return base::EventFilterResult::Continue;
		}
		const auto key = static_cast<QKeyEvent*>(e.get())->key();
		if (key != Qt::Key_Up && key != Qt::Key_Down) {
			return base::EventFilterResult::Continue;
		}
		auto visible = std::vector<Ui::SettingsButton*>();
		visible.reserve(entries->size());
		for (const auto &entry : *entries) {
			if (entry.button->isVisibleTo(host)) {
				visible.push_back(entry.button);
			}
		}
		if (visible.empty()) {
			return base::EventFilterResult::Continue;
		}
		const auto focused = host->window()->focusWidget();
		if (searchField && focused == searchField && key == Qt::Key_Down) {
			visible.front()->setFocus(Qt::TabFocusReason);
			return base::EventFilterResult::Cancel;
		}
		const auto it = ranges::find(visible, focused);
		if (it == end(visible)) {
			return base::EventFilterResult::Continue;
		}
		const auto idx = int(it - begin(visible));
		if (key == Qt::Key_Down) {
			const auto next = (idx + 1 < int(visible.size())) ? (idx + 1) : 0;
			visible[next]->setFocus(Qt::TabFocusReason);
			return base::EventFilterResult::Cancel;
		}
		if (idx == 0 && searchField && searchField->isVisibleTo(host)) {
			searchField->setFocus(Qt::BacktabFocusReason);
		} else {
			const auto prev = (idx > 0) ? (idx - 1) : (int(visible.size()) - 1);
			visible[prev]->setFocus(Qt::BacktabFocusReason);
		}
		return base::EventFilterResult::Cancel;
	});
}

void ToggleReactionAndClose(
		not_null<Window::SessionController*> controller,
		FullMsgId itemId,
		const Data::ReactionId &id,
		const QString &emojiLabel,
		not_null<Ui::GenericBox*> box) {
	const auto owner = &controller->session().data();
	if (const auto item = owner->message(itemId)) {
		if (item->canReact()) {
			item->toggleReaction(id, HistoryReactionSource::Selector);
			Window::AnnounceAccessibleAlert(controller, emojiLabel);
		}
	}
	box->closeBox();
}

} // namespace

QString AccessibleReactionEmoji(
		not_null<Data::Session*> owner,
		const Data::ReactionId &id) {
	if (id.paid()) {
		return QString(QChar(0x2B50));
	}
	if (const auto customId = id.custom()) {
		if (const auto document = owner->document(customId)) {
			if (const auto sticker = document->sticker()) {
				return sticker->alt;
			}
		}
		return {};
	}
	return id.emoji();
}

void ShowAccessibleReactBox(
		not_null<Window::SessionController*> controller,
		not_null<HistoryItem*> item) {
	const auto itemId = item->fullId();
	const auto owner = &controller->session().data();
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(tr::lng_notification_reactions());
		box->addButton(tr::lng_close(), [=] {
			box->closeBox();
		});

		const auto target = owner->message(itemId);
		if (!target) {
			box->addRow(object_ptr<Ui::FlatLabel>(
				box,
				u"Message is unavailable."_q,
				st::boxLabel));
			return;
		}

		const auto entries = box->lifetime().make_state<std::vector<FilterEntry>>();
		const auto filterWrap = box->addRow(
			object_ptr<Ui::InputField>(
				box,
				st::defaultInputField,
				tr::lng_dlg_filter(),
				QString()));
		filterWrap->setAccessibleName(tr::lng_dlg_filter(tr::now));

		const auto chosenIds = [&] {
			auto result = base::flat_set<Data::ReactionId>();
			for (const auto &reaction : target->reactions()) {
				if (reaction.my) {
					result.emplace(reaction.id);
				}
			}
			return result;
		}();

		const auto &current = target->reactions();
		if (!current.empty()) {
			box->addRow(object_ptr<Ui::FlatLabel>(
				box,
				u"Current reactions"_q,
				st::boxLabel));
			for (const auto &reaction : current) {
				const auto emoji = AccessibleReactionEmoji(owner, reaction.id);
				if (emoji.isEmpty()) {
					continue;
				}
				const auto label = (reaction.count > 0)
					? u"%1 %2"_q.arg(emoji).arg(reaction.count)
					: emoji;
				const auto button = box->addRow(
					object_ptr<AccessibleReactionButton>(box, label, label));
				if (target->canReact() && !reaction.id.paid()) {
					button->toggleOn(rpl::single(reaction.my));
				}
				const auto reactionId = reaction.id;
				const auto activate = [=] {
					if (const auto currentItem = owner->message(itemId)) {
						if (currentItem->canReact() && !reactionId.paid()) {
							ToggleReactionAndClose(
								controller,
								itemId,
								reactionId,
								emoji,
								box);
							return;
						}
						box->closeBox();
						ShowAccessibleWhoReactedBox(
							controller,
							currentItem,
							reactionId);
					}
				};
				button->setClickedCallback(activate);
				entries->push_back({ button, label.toLower(), activate });
			}
			if (Api::WhoReactedExists(target, Api::WhoReactedList::All)) {
				const auto whoButton = box->addRow(
					object_ptr<AccessibleReactionButton>(
						box,
						tr::lng_stories_view_reactions(tr::now),
						tr::lng_stories_view_reactions(tr::now)));
				whoButton->setClickedCallback([=] {
					if (const auto currentItem = owner->message(itemId)) {
						box->closeBox();
						ShowAccessibleWhoReactedBox(controller, currentItem);
					}
				});
			}
		}

		if (target->canReact()) {
			const auto possible = Data::LookupPossibleReactions(target, true);
			auto seenIds = base::flat_set<Data::ReactionId>();
			auto pickerItems = std::vector<std::pair<const Data::Reaction*, QString>>();
			const auto addFrom = [&](const std::vector<not_null<const Data::Reaction*>> &list) {
				for (const auto &reaction : list) {
					if (reaction->id.paid() || !seenIds.emplace(reaction->id).second) {
						continue;
					}
					const auto emoji = AccessibleReactionEmoji(owner, reaction->id);
					if (!emoji.isEmpty()) {
						pickerItems.emplace_back(reaction.get(), emoji);
					}
				}
			};
			addFrom(possible.recent);
			addFrom(possible.stickers);

			if (!pickerItems.empty()) {
				box->addRow(object_ptr<Ui::FlatLabel>(
					box,
					u"React"_q,
					st::boxLabel));
				for (const auto &[reaction, emoji] : pickerItems) {
					const auto display = reaction->title.isEmpty()
						? emoji
						: u"%1  %2"_q.arg(emoji, reaction->title);
					const auto button = box->addRow(
						object_ptr<AccessibleReactionButton>(
							box,
							display,
							emoji));
					button->toggleOn(rpl::single(chosenIds.contains(reaction->id)));
					const auto reactionId = reaction->id;
					const auto emojiCopy = emoji;
					const auto activate = [=] {
						ToggleReactionAndClose(
							controller,
							itemId,
							reactionId,
							emojiCopy,
							box);
					};
					button->setClickedCallback(activate);
					entries->push_back({
						button,
						(emoji + ' ' + reaction->title).toLower(),
						activate,
					});
				}
			}
		}

		filterWrap->changes(
		) | rpl::on_next([=] {
			const auto query = filterWrap->getLastText().trimmed().toLower();
			for (const auto &entry : *entries) {
				const auto match = query.isEmpty()
					|| entry.searchText.contains(query);
				entry.button->setVisible(match);
			}
		}, filterWrap->lifetime());

		filterWrap->submits(
		) | rpl::on_next([=] {
			for (const auto &entry : *entries) {
				if (entry.button->isVisibleTo(box) && entry.activate) {
					entry.activate();
					return;
				}
			}
		}, filterWrap->lifetime());

		InstallListArrowNavigation(box, entries, filterWrap);

		box->setFocusCallback([=] {
			if (!entries->empty()) {
				entries->front().button->setFocus(Qt::TabFocusReason);
			} else {
				filterWrap->setFocus();
			}
		});
	}));
}

void ShowAccessibleWhoReactedBox(
		not_null<Window::SessionController*> controller,
		not_null<HistoryItem*> item,
		const Data::ReactionId &filter) {
	const auto itemId = item->fullId();
	const auto peer = item->history()->peer;
	const auto owner = &controller->session().data();
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(TextWithEntities{ u"Reacted"_q }));
		box->addButton(tr::lng_close(), [=] {
			box->closeBox();
		});

		const auto target = owner->message(itemId);
		if (!target) {
			box->addRow(object_ptr<Ui::FlatLabel>(
				box,
				u"Message is unavailable."_q,
				st::boxLabel));
			return;
		}

		if (!target->reactions().empty()) {
			QStringList summary;
			for (const auto &reaction : target->reactions()) {
				const auto emoji = AccessibleReactionEmoji(owner, reaction.id);
				if (!emoji.isEmpty()) {
					summary.push_back(u"%1 %2"_q.arg(emoji).arg(reaction.count));
				}
			}
			if (!summary.isEmpty()) {
				box->addRow(object_ptr<Ui::FlatLabel>(
					box,
					summary.join(u", "_q),
					st::boxLabel));
			}
		}

		const auto statusLabel = box->addRow(object_ptr<Ui::FlatLabel>(
			box,
			u"Loading..."_q,
			st::boxLabel));
		const auto listLayout = box->addRow(
			object_ptr<Ui::VerticalLayout>(box));
		const auto loadMoreWrap = box->addRow(
			object_ptr<Ui::VerticalLayout>(box));

		const auto entries = box->lifetime().make_state<std::vector<FilterEntry>>();
		const auto sender = box->lifetime().make_state<MTP::Sender>(
			&controller->session().mtp());
		const auto nextOffset = box->lifetime().make_state<QString>();
		const auto totalLoaded = box->lifetime().make_state<int>(0);
		const auto requestPage = box->lifetime().make_state<Fn<void()>>();

		*requestPage = [=] {
			using Flag = MTPmessages_GetMessageReactionsList::Flag;
			const auto flags = Flag(0)
				| (nextOffset->isEmpty() ? Flag(0) : Flag::f_offset)
				| (filter.empty() ? Flag(0) : Flag::f_reaction);
			sender->request(MTPmessages_GetMessageReactionsList(
				MTP_flags(flags),
				peer->input(),
				MTP_int(itemId.msg),
				Data::ReactionToMTP(filter),
				MTP_string(*nextOffset),
				MTP_int(kWhoReactedLimit)
			)).done([=](const MTPmessages_MessageReactionsList &result) {
				result.match([&](const MTPDmessages_messageReactionsList &data) {
					owner->processUsers(data.vusers());
					owner->processChats(data.vchats());
					*nextOffset = data.vnext_offset().value_or_empty();
					for (const auto &entry : data.vreactions().v) {
						entry.match([&](const MTPDmessagePeerReaction &reactionData) {
							const auto reactor = owner->peerLoaded(
								peerFromMTP(reactionData.vpeer_id()));
							if (!reactor) {
								return;
							}
							const auto id = Data::ReactionFromMTP(
								reactionData.vreaction());
							const auto emoji = AccessibleReactionEmoji(owner, id);
							const auto text = emoji.isEmpty()
								? reactor->name()
								: u"%1: %2"_q.arg(reactor->name(), emoji);
							const auto button = listLayout->add(
								object_ptr<AccessibleReactionButton>(
									listLayout,
									text,
									text));
							const auto activate = [=] {
								box->closeBox();
								controller->showPeerInfo(reactor);
							};
							button->setClickedCallback(activate);
							entries->push_back({ button, text.toLower(), activate });
							++(*totalLoaded);
						});
					}
					const auto statusText = u"%1 reacted"_q.arg(data.vcount().v);
					statusLabel->setText(statusText);
					loadMoreWrap->clear();
					if (!nextOffset->isEmpty()) {
						const auto moreBtn = loadMoreWrap->add(
							object_ptr<AccessibleReactionButton>(
								loadMoreWrap,
								u"Load more"_q,
								u"Load more"_q));
						moreBtn->setClickedCallback([=] {
							(*requestPage)();
						});
					}
					if (!entries->empty()
						&& box->window()->focusWidget() == box) {
						entries->front().button->setFocus(Qt::TabFocusReason);
					}
					Window::AnnounceAccessibleAlert(
						controller,
						statusText);
				});
			}).fail([=] {
				statusLabel->setText(u"Could not load reactions list."_q);
			}).send();
		};

		InstallListArrowNavigation(box, entries, nullptr);
		if (IsServerMsgId(itemId.msg)
			&& Api::WhoReactedExists(target, Api::WhoReactedList::All)) {
			(*requestPage)();
		} else {
			statusLabel->setText(target->reactions().empty()
				? u"No reactions yet."_q
				: u"Individual reactors are not available in this chat."_q);
		}
	}));
}

} // namespace HistoryView::Reactions
