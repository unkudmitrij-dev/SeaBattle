#include "ShipResources.h"

#include <iostream>
#include <stdexcept>
#include <string>

// Порядок соответствует ShipVisualType; ориентации — SE и SW.
static const char* const textureNames[] = {
    "patrol_1", "destroyer_2", "cruiser_3", "submarine_3", "battleship_4"
};

ShipResources::ShipResources(const std::filesystem::path& assetsDirectory) {
    loadTextures(assetsDirectory);
}

const sf::Texture& ShipResources::texture(ShipVisualType type, Direction direction) const {
    int orientation = 0;
    if (direction == Direction::Vertical) {
        orientation = 1;
    }
    return textures_[static_cast<int>(type)][orientation];
}

void ShipResources::loadTextures(const std::filesystem::path& assetsDirectory) {
    for (int type = 0; type < TypeCount; ++type) {
        for (int orientation = 0; orientation < 2; ++orientation) {
            std::string suffix = "_SE.png";
            if (orientation == 1) {
                suffix = "_SW.png";
            }
            const std::filesystem::path path = assetsDirectory / "ships" /
                (std::string(textureNames[type]) + suffix);
            if (!textures_[type][orientation].loadFromFile(path)) {
                throw std::runtime_error("Cannot load image: " + path.string());
            }
            textures_[type][orientation].setSmooth(true);
            // Для сильного уменьшения картинки используем mipmap.
            if (!textures_[type][orientation].generateMipmap()) {
                std::cerr << "Mipmap unavailable: " << path << '\n';
            }
        }
    }
}
