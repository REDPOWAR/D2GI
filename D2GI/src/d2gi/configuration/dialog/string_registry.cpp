
#include "d2gi/configuration/dialog/string_registry.h"

#include <windows.h>

#include <cstddef>

#include "d2gi/localization/language.h"

namespace d2gi::configuration::dialog {

using std::size_t;
using localization::Language;

static constexpr StringRegistry::StringSet LocalizedStringsMap[]{
    {
        TEXT("D2GI: Settings"),
        TEXT("Show this settings window on every game startup"),
        TEXT("OK"),
        TEXT("Set defaults"),
        TEXT("Video"),
        TEXT("Patches"),
        TEXT("Screenshots"),
        TEXT("Textures"),
        {TEXT("Windowed"), TEXT("Borderless window"), TEXT("Fullscreen")},
        TEXT("Auto"),
        TEXT("Set manually"),
        TEXT("Disabled"),
        TEXT("Max"),
        TEXT("Unlimited"),
        TEXT("Mode"),
        TEXT("Vertical synchronization"),
        TEXT("Resolution"),
        TEXT("Frame rate"),
        TEXT("Anisotropic filtering"),
        TEXT("Anti-aliasing (MSAA)"),
        TEXT("Translucent objects fix"),
        TEXT("Enable game functions hooking"),
        TEXT("UI adaptation"),
        TEXT("Mirrors fix"),
        TEXT("Disable one core affinity (for version 8.2)"),
        TEXT("Save path"),
        TEXT("Format"),
        TEXT("Texture addressing overrides"),
        TEXT("About D2GI"),
        TEXT("Authors")
    },
    {
        TEXT("D2GI: Настройки"),
        TEXT("Открывать это окно с настройками всегда при запуске игры"),
        TEXT("ОК"),
        TEXT("По умолчанию"),
        TEXT("Видео"),
        TEXT("Патчи"),
        TEXT("Скриншоты"),
        TEXT("Текстуры"),
        {TEXT("Оконный"), TEXT("Окно без рамки"), TEXT("Полноэкранный")},
        TEXT("Авто"),
        TEXT("Задать вручную"),
        TEXT("Отключено"),
        TEXT("Максимум"),
        TEXT("Неограничено"),
        TEXT("Режим"),
        TEXT("Вертикальная синхронизация"),
        TEXT("Разрешение"),
        TEXT("Частота кадров"),
        TEXT("Анизотропная фильтрация"),
        TEXT("Сглаживание (MSAA)"),
        TEXT("Исправление полупрозрачных объектов"),
        TEXT("Включить перехват игровых функций"),
        TEXT("Адаптация игрового интерфейса"),
        TEXT("Исправление зеркал"),
        TEXT("Отключить привязку к одному ядру процессора (для версии 8.2)"),
        TEXT("Путь для сохранения"),
        TEXT("Формат"),
        TEXT("Переопределения адресации текстур"),
        TEXT("О D2GI"),
        TEXT("Авторы")
    }
};

const StringRegistry::StringSet& StringRegistry::GetLocalizedStringSet(Language language) {
    return LocalizedStringsMap[static_cast<size_t>(language)];
}

}
