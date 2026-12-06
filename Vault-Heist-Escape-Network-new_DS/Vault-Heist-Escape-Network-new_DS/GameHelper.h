#pragma once

#include <SFML/Graphics.hpp>
#include "Graph.h"
#include <cmath>

class GameHelper
{
public:

    static const unsigned WINDOW_W = 1280;
    static const unsigned WINDOW_H = 720;

    static const float GRAPH_LEFT;
    static const float GRAPH_RIGHT;
    static const float GRAPH_TOP;
    static const float GRAPH_BOTTOM;
    static const float NODE_RADIUS;

    static const sf::Color INK;
    static const sf::Color GOLD;
    static const sf::Color CYAN;

    static float minFloat(float a, float b);
    static float maxFloat(float a, float b);

    static sf::Vector2f mapPoint(
        const ::Vertex& v,
        float minX,
        float maxX,
        float minY,
        float maxY
    );

    static float distance(
        sf::Vector2f a,
        sf::Vector2f b
    );

    static bool edgeAllows(
        const Graph* graph,
        int fromID,
        int toID
    );
};