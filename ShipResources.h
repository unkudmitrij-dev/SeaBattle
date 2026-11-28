#pragma once

#include "FleetVisuals.h"
#include <SFML/Graphics/Texture.hpp>
#include <filesystem>

// Общие GPU-ресурсы создаются после окна и живут дольше обоих BoardView.
class ShipResources {
public:
    explicit ShipResources(const std::filesystem::path& assetsDirectory);

    const sf::Texture& texture(ShipVisualType type, Direction direction) const;

private:
    static constexpr int TypeCount = 5;
    sf::Texture textures_[TypeCount][2];

    void loadTextures(const std::filesystem::path& assetsDirectory);
};
