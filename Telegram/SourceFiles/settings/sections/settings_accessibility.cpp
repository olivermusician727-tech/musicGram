/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "settings/sections/settings_accessibility.h"

#include "core/application.h"
#include "core/core_settings.h"
#include "lang/lang_keys.h"
#include "settings/sections/settings_main.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_accessible_announcer.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

using namespace Builder;

void BuildVoiceTranscriptionSection(SectionBuilder &builder) {
	const auto settings = &Core::App().settings();

	builder.addSubsectionTitle({
		.id = u"accessibility/voice"_q,
		.title = tr::lng_settings_accessibility_voice_section(),
		.keywords = {
			u"voice"_q,
			u"transcribe"_q,
			u"transcription"_q,
			u"speech"_q,
		},
	});

	const auto toggle = builder.addButton({
		.id = u"accessibility/inline_transcribe"_q,
		.title = tr::lng_settings_accessibility_inline_transcribe(),
		.st = &st::settingsButtonNoIcon,
		.toggled = settings->inlineTranscribeButtonValue(),
		.keywords = {
			u"transcribe"_q,
			u"voice"_q,
			u"inline"_q,
			u"context menu"_q,
		},
	});
	if (toggle) {
		toggle->toggledValue(
		) | rpl::filter([=](bool value) {
			return (value != settings->inlineTranscribeButton());
		}) | rpl::on_next([=](bool value) {
			settings->setInlineTranscribeButton(value);
			Core::App().saveSettingsDelayed();
			Window::AnnounceAccessibleAlert(value
				? tr::lng_sr_checked(tr::now)
				: tr::lng_sr_not_checked(tr::now));
		}, toggle->lifetime());
	}

	builder.addDividerText(tr::lng_settings_accessibility_inline_transcribe_about());
}

void BuildMediaMetadataSection(SectionBuilder &builder) {
	const auto settings = &Core::App().settings();

	const auto toggle = builder.addCheckbox({
		.id = u"accessibility/hide_media_metadata"_q,
		.title = tr::lng_settings_accessibility_hide_media_metadata(),
		.checked = settings->hideMediaMetadata(),
		.keywords = {
			u"photo"_q,
			u"video"_q,
			u"filename"_q,
			u"dimensions"_q,
			u"metadata"_q,
		},
	});
	if (toggle) {
		toggle->checkedChanges(
		) | rpl::filter([=](bool value) {
			return (value != settings->hideMediaMetadata());
		}) | rpl::on_next([=](bool value) {
			settings->setHideMediaMetadata(value);
			Core::App().saveSettingsDelayed();
			Window::AnnounceAccessibleAlert(value
				? tr::lng_sr_checked(tr::now)
				: tr::lng_sr_not_checked(tr::now));
		}, toggle->lifetime());
	}

	builder.addDividerText(
		tr::lng_settings_accessibility_hide_media_metadata_about());
}

void BuildGroupedMediaSection(SectionBuilder &builder) {
	const auto settings = &Core::App().settings();

	builder.addSkip();
	builder.addSubsectionTitle({
		.id = u"accessibility/grouped_media"_q,
		.title = tr::lng_settings_accessibility_grouped_section(),
		.keywords = {
			u"grouped"_q,
			u"album"_q,
			u"playlist"_q,
			u"tracks"_q,
			u"music"_q,
			u"files"_q,
		},
	});

	builder.add([settings](const WidgetContext &ctx) {
		const auto container = ctx.container.get();
		auto wrap = object_ptr<Ui::VerticalLayout>(container);
		const auto inner = wrap.data();

		const auto group = std::make_shared<Ui::RadioenumGroup<bool>>(
			settings->groupedMediaIndividual());
		const auto addRadio = [&](bool value, const QString &label) {
			inner->add(
				object_ptr<Ui::Radioenum<bool>>(
					inner,
					group,
					value,
					label,
					st::settingsSendType),
				st::settingsSendTypePadding);
		};

		addRadio(
			true,
			tr::lng_settings_accessibility_grouped_individual(tr::now));
		addRadio(
			false,
			tr::lng_settings_accessibility_grouped_together(tr::now));

		group->value() | rpl::filter([=](bool value) {
			return (value != settings->groupedMediaIndividual());
		}) | rpl::on_next([=](bool value) {
			settings->setGroupedMediaIndividual(value);
			Core::App().saveSettingsDelayed();
			Window::AnnounceAccessibleAlert(tr::lng_sr_checked(tr::now));
		}, inner->lifetime());

		return SectionBuilder::WidgetToAdd{ .widget = std::move(wrap) };
	}, [] {
		return SearchEntry{
			.id = u"accessibility/grouped_media_mode"_q,
			.title = tr::lng_settings_accessibility_grouped_individual(tr::now),
			.keywords = { u"grouped"_q, u"album"_q, u"individual"_q, u"tab"_q },
		};
	});

	builder.addSkip();
}

class Accessibility : public Section<Accessibility> {
public:
	Accessibility(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = Accessibility::Id(),
	.parentId = MainId(),
	.title = &tr::lng_settings_accessibility,
	.icon = &st::menuIconInfo,
}, [](SectionBuilder &builder) {
	BuildVoiceTranscriptionSection(builder);
	BuildMediaMetadataSection(builder);
	BuildGroupedMediaSection(builder);
});

const SectionBuildMethod kAccessibilitySection = kMeta.build;

Accessibility::Accessibility(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> Accessibility::title() {
	return tr::lng_settings_accessibility();
}

void Accessibility::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);

	build(content, kAccessibilitySection);

	Ui::ResizeFitChild(this, content);
}

} // namespace

Type AccessibilityId() {
	return Accessibility::Id();
}

} // namespace Settings
