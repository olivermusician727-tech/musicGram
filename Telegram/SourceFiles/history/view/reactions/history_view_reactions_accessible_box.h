/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "data/data_message_reaction_id.h"

class HistoryItem;

namespace Data {
class Session;
} // namespace Data

namespace Window {
class SessionController;
} // namespace Window

namespace HistoryView::Reactions {

[[nodiscard]] QString AccessibleReactionEmoji(
	not_null<Data::Session*> owner,
	const Data::ReactionId &id);

void ShowAccessibleReactBox(
	not_null<Window::SessionController*> controller,
	not_null<HistoryItem*> item);

void ShowAccessibleWhoReactedBox(
	not_null<Window::SessionController*> controller,
	not_null<HistoryItem*> item,
	const Data::ReactionId &filter = {});

} // namespace HistoryView::Reactions
