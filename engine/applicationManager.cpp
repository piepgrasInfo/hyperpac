#include "engine/applicationManager.h"
#include "engine/application.h"

#include <algorithm>
#include <ranges>

std::size_t ApplicationManager::add(Application &app)
{
    entries.push_back(Entry{&app});
    return entries.size() - 1;
}

std::size_t ApplicationManager::size() const
{
    return entries.size();
}

Application &ApplicationManager::at(std::size_t i) const
{
    return *entries.at(i).app;
}

bool ApplicationManager::isShown(std::size_t i) const
{
    return exists(i) && entries[i].shown;
}

void ApplicationManager::show(std::size_t i)
{
    if(!exists(i))
        return;

    entries[i].shown    = true;
    entries[i].shownAt  = ++clock;
}

void ApplicationManager::hide(std::size_t i)
{
    if(exists(i))
        entries[i].shown = false;
}

void ApplicationManager::toggle(std::size_t i)
{
    if(isShown(i))  hide(i);
    else            show(i);
}

void ApplicationManager::showOnly(std::size_t i)
{
    if(!exists(i))
        return;

    for(Entry &entry : entries)
        entry.shown = false;
    show(i);
}

void ApplicationManager::showNext()
{
    if(entries.empty())
        return;

    const std::optional<std::size_t> top = topmost();
    showOnly(top ? (*top + 1) % entries.size() : 0);
}

void ApplicationManager::showPrevious()
{
    if(entries.empty())
        return;

    const std::optional<std::size_t> top = topmost();
    showOnly(top ? (*top + entries.size() - 1) % entries.size() : entries.size() - 1);
}

std::vector<Application *> ApplicationManager::drawOrder() const
{
    std::vector<const Entry *> shown;
    for(const Entry &entry : entries)
        if(entry.shown)
            shown.push_back(&entry);
    std::ranges::sort(shown, {}, &Entry::shownAt);

    std::vector<Application *> order;
    order.reserve(shown.size());
    for(const Entry *entry : shown)
        order.push_back(entry->app);
    return order;
}

bool ApplicationManager::dispatch(const InputEvent &event) const
{
    for(Application *app : drawOrder() | std::views::reverse)
        if(app->handle(event))
            return true;
    return false;
}

bool *ApplicationManager::shownFlag(std::size_t i)
{
    return &entries.at(i).shown;
}

void ApplicationManager::shownChanged(std::size_t i)
{
    if(isShown(i))
        entries[i].shownAt = ++clock;
}

bool ApplicationManager::exists(std::size_t i) const
{
    return i < entries.size();
}

std::optional<std::size_t> ApplicationManager::topmost() const
{
    std::optional<std::size_t> top;
    for(std::size_t i = 0; i < entries.size(); ++i)
        if(entries[i].shown && (!top || entries[i].shownAt > entries[*top].shownAt))
            top = i;
    return top;
}
