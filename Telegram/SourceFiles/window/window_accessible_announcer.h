/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

class QWidget;
class QString;

namespace Window {

void AnnounceAccessibleAlert(const QString &text);
void AnnounceAccessibleAlert(QWidget *context, const QString &text);

} // namespace Window
