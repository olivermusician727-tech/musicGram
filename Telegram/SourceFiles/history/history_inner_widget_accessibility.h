/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtGui/QAccessible>

class History;
class HistoryItem;

namespace HistoryView {

class Element;

enum class MessageSubItem : int {
	Seen,
	Sender,
	ViaBot,
	Reply,
	Forward,
	MediaType,
	Download,
	Played,
	Artist,
	Title,
	Filename,
	Duration,
	Dimensions,
	FileSize,
	Message,
	Delivery,
	Edited,
	Time,
	Reactions,
	Views,
	Signature,
	Pinned,
	WebSite,
	WebTitle,
	WebDescription,
	PollQuestion,
	PollOptions,
	PollStatus,
	ContactName,
	ContactPhone,
	Location,
	StickerEmoji,
	GameTitle,
	GameDescription,
	InvoiceTitle,
	InvoiceAmount,
	Spoiler,
	Dice,
	Giveaway,
	TodoTitle,
	TodoItems,
	Factcheck,
	ForwardDate,
	ForwardAuthor,
	PaidReactions,

	Count,
};

struct MessageAccessibilityOptions {
	bool selected = false;
	bool includeDate = false;
	bool groupedSummary = false;
	int groupedCount = 0;
	bool groupedPlaylist = false;
};

struct AccessibleHistoryRow {
	enum class Kind : uchar {
		Message,
		UnreadBar,
		DateHeader,
		GroupPart,
	};
	not_null<Element*> view;
	not_null<HistoryItem*> item;
	Kind kind = Kind::Message;
	int groupPartIndex = -1;
};

[[nodiscard]] std::vector<AccessibleHistoryRow> BuildAccessibleHistoryRows(
	const std::vector<Element*> &elements,
	const Element *unreadBar,
	bool splitGroups);

[[nodiscard]] QString DateHeaderAccessibilityName(
	not_null<const Element*> view);

[[nodiscard]] QString MessageAccessibilityName(
	not_null<const Element*> view,
	not_null<History*> history);
[[nodiscard]] QString MessageAccessibilityName(
	not_null<const Element*> view,
	not_null<const HistoryItem*> item,
	not_null<History*> history,
	const MessageAccessibilityOptions &options);
[[nodiscard]] QString UnreadBarAccessibilityName(
	not_null<const Element*> barElement);
[[nodiscard]] QString MessageSubItemLabel(MessageSubItem item);
[[nodiscard]] QString MessageSubItemValue(
	not_null<const Element*> view,
	not_null<History*> history,
	MessageSubItem item);
[[nodiscard]] std::vector<MessageSubItem> ActiveMessageSubItems(
	not_null<const Element*> view,
	not_null<History*> history);
[[nodiscard]] HistoryItem *AccessibilityItemAtIndex(
	int index,
	const std::vector<Element*> &elements,
	int barIndex);

[[nodiscard]] int TransferProgressPercent(not_null<const HistoryItem*> item);

struct InteractiveSubItem {
	enum class Kind {
		Reply,
		TextLink,
		Transcribe,
		Comments,
		InlineButton,
		Reaction,
		GroupPart,
	};
	Kind kind = Kind::TextLink;
	QAccessible::Role role = QAccessible::Link;
	QString name;
	QString value;
	ClickHandlerPtr link;
	QRect rect;
	int gridRow = -1;
	int gridColumn = -1;
	bool checkable = false;
	bool checked = false;
};

[[nodiscard]] std::vector<InteractiveSubItem> CollectInteractiveSubItems(
	not_null<const Element*> view,
	not_null<History*> history);
[[nodiscard]] std::vector<InteractiveSubItem> CollectInteractiveSubItems(
	not_null<const Element*> view,
	not_null<HistoryItem*> item,
	not_null<History*> history,
	int groupPartIndex = -1);

[[nodiscard]] int FindInlineGridNeighbor(
	const std::vector<InteractiveSubItem> &items,
	int currentIndex,
	int key);

[[nodiscard]] QRect InteractiveSubItemWidgetRect(
	const InteractiveSubItem &subItem,
	const QRect &messageRect);

[[nodiscard]] QString MediaItemAccessibilityName(
	not_null<const HistoryItem*> item,
	bool selected = false);

} // namespace HistoryView
