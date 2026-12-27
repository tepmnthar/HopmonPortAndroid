#include "Menu.hpp"
namespace hop {
void Menu::enter(Screen target) {
    screen = target;
    frame = choice = 0;
    changing = false;
    // Keep the previous edge between menus so a held confirm advances only once.
}

MenuResult Menu::back() {
    switch (screen) {
    case Logo:
        return {Title};
    case Ending:
        return {Logo};
    case Title:
        return {Title, 0, true};
    case Select:
        if (!changing)
            return {Title};
        changing = false;
        return {Select};
    default:
        return {screen};
    }
}

MenuResult Menu::step(const Keys& keys) {
    bool cancel = keys.cancel && !last.cancel;
    int d = keys.direction();
    int arrow = d >= 0 && !last.dir[d] ? d : -1;
    bool ok = keys.ok && !last.ok;
    last = keys;
    if (cancel)
        return back();
    ++frame;
    if (screen == Logo)
        return {frame >= 950 || ok ? Title : Logo, frame == 50 ? 317 : 0};
    if (screen == Ending)
        return {ok ? Logo : Ending};
    MenuResult result{screen};
    if (changing) {
        if (arrow == 1 || arrow == 3) {
            level = 1 + (level - 1 + (arrow == 1 ? 1 : -1) + unlocked) % unlocked;
            result.moved = true;
        }
        if (ok) {
            changing = false;
            result.sound = 237;
        }
        return result;
    }
    const int count = screen == Title ? 2 : 3;
    if (arrow == 0 || arrow == 2) {
        choice = (choice + (arrow == 0 ? -1 : 1) + count) % count;
        result.moved = true;
    }
    if (ok) {
        result.sound = 237;
        if (screen == Title) {
            if (choice == 0)
                result.target = Select;
            else
                result.exit = true;
        } else if (choice == 2)
            result.target = Title;
        else if (choice == 1)
            changing = true;
        else
            result.target = Play;
    }
    return result;
}
} // namespace hop
