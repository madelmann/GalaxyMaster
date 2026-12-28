// Interface part of Renderer: top bar, planet info box and build menu.
#include "render/Renderer.hpp"

#include "core/WorldRules.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace gm {
namespace {

constexpr float kGlyphSize = static_cast<float>(SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE);

// Slot geometry inside interface_top.bmp.
constexpr std::array<float, 3> kTopSlotX{6.0F, 86.0F, 166.0F};
constexpr float kTopSlotWidth = 74.0F;

// Usable black area inside interface_minimap.bmp, relative to the panel.
constexpr float kInfoLeft = 14.0F;
constexpr float kInfoRight = 137.0F;
constexpr float kInfoTop = 16.0F;
constexpr float kInfoLineHeight = 12.0F;

constexpr SDL_Color kTextColor{235, 238, 245, 255};
constexpr SDL_Color kLabelColor{140, 150, 185, 255};
constexpr SDL_Color kOwnColor{90, 230, 110, 255};
constexpr SDL_Color kWarningColor{255, 95, 80, 255};

float textWidth(const std::string& text) {
    return static_cast<float>(text.size()) * kGlyphSize;
}

std::string credits(int amount) {
    return std::to_string(amount) + " Cr";
}

std::string describeBuilding(const BuildingDefinition& definition) {
    std::string text = definition.name + ": " + credits(definition.cost.credits) +
                       ", " + std::to_string(definition.industryRequired) +
                       " industry";
    if (definition.energyDemand > 0) {
        text += ", uses " + std::to_string(definition.energyDemand) + " energy";
    }
    const BuildingProduction& production = definition.production;
    std::string gains;
    const auto addGain = [&](int amount, const char* unit) {
        if (amount != 0) gains += "  +" + std::to_string(amount) + unit;
    };
    addGain(production.planet.industry, " industry");
    addGain(production.planet.energy, " energy");
    addGain(production.planet.research, " research");
    addGain(production.factionPerSecond.credits, " Cr/s");
    return text + gains;
}

} // namespace

bool Renderer::loadInterface() {
    const auto loadTexture = [&](const std::string& name, SDL_Texture*& texture,
                                 bool magentaKey = false) {
        const std::string path = "data/Images/Interface/" + name;
        SDL_Surface* surface = SDL_LoadBMP(path.c_str());
        if (!surface) {
            SDL_Log("Could not load interface image %s: %s", path.c_str(), SDL_GetError());
            return false;
        }
        if (magentaKey) {
            SDL_SetSurfaceColorKey(surface, true,
                                   SDL_MapSurfaceRGB(surface, 255, 0, 255));
        }
        texture = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!texture) {
            SDL_Log("Could not create interface texture %s: %s", path.c_str(), SDL_GetError());
            return false;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        return true;
    };

    return loadTexture("interface_top.bmp", interface_.top) &&
           loadTexture("interface_topright.bmp", interface_.topRight) &&
           loadTexture("interface_minimap.bmp", interface_.bottomLeft) &&
           loadTexture("interface_bottommiddle.bmp", interface_.bottomMiddle) &&
           loadTexture("interface_bottomright.bmp", interface_.bottomRight) &&
           loadTexture("button_rahmen.bmp", interface_.buttonFrame) &&
           loadTexture("commandcentre.bmp", interface_.colonizeIcon) &&
           loadTexture("PlanetSelection.bmp", interface_.planetSelection, true);
}

void Renderer::unloadInterface() {
    for (SDL_Texture* texture :
         {interface_.top, interface_.topRight, interface_.bottomLeft,
          interface_.bottomMiddle, interface_.bottomRight,
          interface_.buttonFrame, interface_.colonizeIcon,
          interface_.planetSelection}) {
        if (texture) SDL_DestroyTexture(texture);
    }
    interface_ = {};
}

void Renderer::drawText(float x, float y, const std::string& text, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
    SDL_RenderDebugText(renderer_, x, y, text.c_str());
}

void Renderer::drawOutlinedText(float x, float y, const std::string& text,
                                SDL_Color color) {
    constexpr SDL_Color kOutline{10, 12, 30, 255};
    for (float dx : {-1.0F, 0.0F, 1.0F}) {
        for (float dy : {-1.0F, 0.0F, 1.0F}) {
            if (dx != 0.0F || dy != 0.0F) drawText(x + dx, y + dy, text, kOutline);
        }
    }
    drawText(x, y, text, color);
}

void Renderer::drawPlanetSelection(const GameContext& context) {
    const Camera& camera = context.presentation.camera;
    // The ring belongs to the galaxy overview; hide it once zooming in starts.
    if (camera.zoom > kMinCameraZoom) return;
    const Planet* planet = context.world.findPlanet(context.interface.selectedPlanetId);
    if (!planet) return;
    const Vec2 screen = camera.worldToScreen(planet->position);
    const float size = static_cast<float>(planet->radius * 2.0 * camera.zoom * 1.2);
    const SDL_FRect ring{static_cast<float>(screen.x) - size * 0.5F,
                         static_cast<float>(screen.y) - size * 0.5F, size, size};
    SDL_RenderTexture(renderer_, interface_.planetSelection, nullptr, &ring);
}

void Renderer::drawInterface(const GameContext& context) {
    drawTopBar(context);

    const UiRect& panel = context.bottomPanel.panelRect();
    float leftWidth = 0.0F;
    float rightWidth = 0.0F;
    SDL_GetTextureSize(interface_.bottomLeft, &leftWidth, nullptr);
    SDL_GetTextureSize(interface_.bottomRight, &rightWidth, nullptr);
    const SDL_FRect left{panel.x, panel.y, leftWidth, panel.height};
    const SDL_FRect middle{panel.x + leftWidth, panel.y,
                           std::max(panel.width - leftWidth - rightWidth, 0.0F),
                           panel.height};
    const SDL_FRect right{panel.x + panel.width - rightWidth, panel.y,
                          rightWidth, panel.height};
    SDL_RenderTexture(renderer_, interface_.bottomMiddle, nullptr, &middle);
    SDL_RenderTexture(renderer_, interface_.bottomRight, nullptr, &right);
    SDL_RenderTexture(renderer_, interface_.bottomLeft, nullptr, &left);

    drawPlanetInfo(context);
    drawBuildMenu(context);
}

void Renderer::drawTopBar(const GameContext& context) {
    const UiRect& bar = context.bottomPanel.topBarRect();
    float leftWidth = 0.0F;
    SDL_GetTextureSize(interface_.top, &leftWidth, nullptr);
    const SDL_FRect left{bar.x, bar.y, leftWidth, bar.height};
    const SDL_FRect rest{bar.x + leftWidth, bar.y,
                         std::max(bar.width - leftWidth, 0.0F), bar.height};
    SDL_RenderTexture(renderer_, interface_.topRight, nullptr, &rest);
    SDL_RenderTexture(renderer_, interface_.top, nullptr, &left);

    const WorldState& world = context.world;
    const Faction& faction = world.localFaction();
    const auto ownedPlanets = std::count_if(
        world.galaxy.planets().begin(), world.galaxy.planets().end(),
        [&](const Planet& planet) { return planet.ownerFactionId == faction.id; });
    const std::array<std::string, 3> values{
        credits(faction.resources.credits),
        "+" + std::to_string(
                  WorldRules::incomePerSecond(world, faction.id).credits) + " Cr/s",
        std::to_string(ownedPlanets) + (ownedPlanets == 1 ? " planet" : " planets")};
    for (std::size_t slot = 0; slot < values.size(); ++slot) {
        drawOutlinedText(
            std::round(bar.x + kTopSlotX[slot] +
                       (kTopSlotWidth - textWidth(values[slot])) * 0.5F),
            bar.y + 6.0F, values[slot], kTextColor);
    }
}

void Renderer::drawPlanetInfo(const GameContext& context) {
    const WorldState& world = context.world;
    const Planet* planet = world.findPlanet(context.interface.selectedPlanetId);
    if (!planet) return;

    const UiRect& panel = context.bottomPanel.panelRect();
    const float left = panel.x + kInfoLeft;
    const float right = panel.x + kInfoRight;
    float y = panel.y + kInfoTop;
    const auto line = [&](const std::string& text, SDL_Color color) {
        drawText(left, y, text, color);
        y += kInfoLineHeight;
    };
    const auto valueLine = [&](const std::string& label, const std::string& value,
                               SDL_Color color) {
        drawText(right - textWidth(value), y, value, color);
        line(label, kLabelColor);
    };

    line("Planet " + std::to_string(planet->id), kTextColor);
    line(planetTypeName(planet->type), kLabelColor);
    const bool own = planet->ownerFactionId == world.localFactionId;
    if (own) {
        line("Your planet", kOwnColor);
    } else if (planet->ownerFactionId == 0) {
        line("Unclaimed", kTextColor);
    } else {
        // What a rival planet reveals is an open design question; show no numbers.
        line("Rival planet", kWarningColor);
        return;
    }

    y += 4.0F;
    // An energy shortage slows industry and research, so mark all three lines.
    const SDL_Color color = planet->efficiency() < 1.0 ? kWarningColor : kTextColor;
    valueLine("Industry",
              std::to_string(std::lround(planet->effectiveIndustry())) + "/s", color);
    valueLine("Energy",
              std::to_string(planet->energyDemand) + "/" +
                  std::to_string(planet->production.energy), color);
    valueLine("Research",
              std::to_string(std::lround(planet->effectiveResearch())), color);
    if (!own) return;

    y += 4.0F;
    const auto orderIt = world.constructionQueues.find(planet->id);
    if (orderIt == world.constructionQueues.end()) {
        line("No construction", kLabelColor);
        return;
    }
    const ConstructionOrder& order = orderIt->second;
    const BuildingDefinition* definition =
        WorldRules::buildingDefinition(order.buildingType);
    line(definition ? definition->name : "Building", kTextColor);

    const double progress = order.requiredIndustry > 0
                                ? std::clamp(order.accumulatedIndustry /
                                                 order.requiredIndustry, 0.0, 1.0)
                                : 1.0;
    const SDL_FRect frame{left, y - 1.0F, right - left, 8.0F};
    const SDL_FRect fill{frame.x + 1.0F, frame.y + 1.0F,
                         (frame.w - 2.0F) * static_cast<float>(progress),
                         frame.h - 2.0F};
    SDL_SetRenderDrawColor(renderer_, 40, 200, 60, 255);
    SDL_RenderFillRect(renderer_, &fill);
    SDL_SetRenderDrawColor(renderer_, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255);
    SDL_RenderRect(renderer_, &frame);
    y += kInfoLineHeight - 1.0F;

    drawText(left, y, std::to_string(static_cast<int>(progress * 100.0)) + "%",
             kTextColor);
    const double industry = planet->effectiveIndustry();
    const bool stalled = industry <= 0.0;
    const std::string remaining =
        stalled ? "stalled"
                : std::to_string(static_cast<int>(std::ceil(
                      (order.requiredIndustry - order.accumulatedIndustry) /
                      industry))) + "s";
    drawText(right - textWidth(remaining), y, remaining,
             stalled ? kWarningColor : kTextColor);
}

void Renderer::drawBuildMenu(const GameContext& context) {
    const int availableCredits = context.world.localFaction().resources.credits;
    const InterfaceState& interface = context.interface;

    for (const InterfaceButton& button : context.bottomPanel.buttons()) {
        const bool colonize = button.action == InterfaceAction::Colonize;
        const bool active =
            colonize ? interface.mode == InterfaceMode::Colonize
                     : button.buildingType &&
                           interface.buildingPlacementType == button.buildingType;
        const bool hovered = interface.hoveredButton &&
                             interface.hoveredButton->action == button.action &&
                             interface.hoveredButton->buildingType == button.buildingType;
        const SDL_FRect frame{button.rect.x, button.rect.y,
                              button.rect.width, button.rect.height};
        SDL_RenderTexture(renderer_, interface_.buttonFrame, nullptr, &frame);

        SDL_Texture* icon = colonize ? interface_.colonizeIcon
                            : button.buildingType ? buildingImage(*button.buildingType)
                                                  : nullptr;
        if (icon) {
            float iconWidth = 1.0F;
            float iconHeight = 1.0F;
            SDL_GetTextureSize(icon, &iconWidth, &iconHeight);
            const float scale = (frame.w - 14.0F) / std::max(iconWidth, iconHeight);
            const SDL_FRect iconRect{
                frame.x + (frame.w - iconWidth * scale) * 0.5F,
                frame.y + (frame.h - iconHeight * scale) * 0.5F,
                iconWidth * scale, iconHeight * scale};
            SDL_RenderTexture(renderer_, icon, nullptr, &iconRect);
        }
        if (active || hovered) {
            if (active) SDL_SetRenderDrawColor(renderer_, 255, 210, 70, 255);
            else SDL_SetRenderDrawColor(renderer_, 110, 130, 220, 255);
            const SDL_FRect outline{frame.x - 1.0F, frame.y - 1.0F,
                                    frame.w + 2.0F, frame.h + 2.0F};
            SDL_RenderRect(renderer_, &outline);
        }

        const BuildingDefinition* definition =
            button.buildingType ? WorldRules::buildingDefinition(*button.buildingType)
                                : nullptr;
        std::string price = "free";
        SDL_Color priceColor = kTextColor;
        if (!colonize && definition) {
            price = credits(definition->cost.credits);
            if (definition->cost.credits > availableCredits) priceColor = kWarningColor;
        }
        drawText(std::round(frame.x + (frame.w - textWidth(price)) * 0.5F),
                 frame.y + frame.h + 5.0F, price, priceColor);

        if (hovered) {
            const std::string details =
                colonize ? "Colonize an unclaimed planet"
                         : definition ? describeBuilding(*definition) : "";
            const UiRect& panel = context.bottomPanel.panelRect();
            drawOutlinedText(panel.x + 160.0F, panel.y + 10.0F, details, kTextColor);
        }
    }
}

} // namespace gm
