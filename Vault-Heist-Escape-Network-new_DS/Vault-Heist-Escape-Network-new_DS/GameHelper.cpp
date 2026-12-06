
#include "GameHelper.h"

const float GameHelper::GRAPH_LEFT = 105.f;
const float GameHelper::GRAPH_RIGHT = 870.f;
const float GameHelper::GRAPH_TOP = 175.f;
const float GameHelper::GRAPH_BOTTOM = 570.f;
const float GameHelper::NODE_RADIUS = 27.f;

const sf::Color GameHelper::INK(13, 19, 29);
const sf::Color GameHelper::GOLD(255, 197, 83);
const sf::Color GameHelper::CYAN(87, 220, 222);

float GameHelper::minFloat(float a, float b)
{
    return a < b ? a : b;
}

float GameHelper::maxFloat(float a, float b)
{
    return a > b ? a : b;
}

sf::Vector2f GameHelper::mapPoint(
    const ::Vertex& v,
    float minX,
    float maxX,
    float minY,
    float maxY
)
{
    float x = 0.5f;
    float y = 0.5f;

    if (maxX > minX)
        x = (v.x - minX) / (maxX - minX);

    if (maxY > minY)
        y = (v.y - minY) / (maxY - minY);

    return sf::Vector2f(
        GRAPH_LEFT + 65.f +
        x * (GRAPH_RIGHT - GRAPH_LEFT - 130.f),

        GRAPH_TOP + 45.f +
        y * (GRAPH_BOTTOM - GRAPH_TOP - 90.f)
    );
}

float GameHelper::distance(
    sf::Vector2f a,
    sf::Vector2f b
)
{
    float x = a.x - b.x;
    float y = a.y - b.y;

    return std::sqrt(x * x + y * y);
}

bool GameHelper::edgeAllows(
    const Graph* graph,
    int fromID,
    int toID
)
{
    if (!graph)
        return false;

    for (int i = 0; i < graph->getEdgeCount(); i++)
    {
        const Edge* e = graph->getEdgeAt(i);

        if (!e)
            continue;

        if (e->fromID == fromID &&
            e->toID == toID)
            return true;

        if (!e->directed &&
            e->fromID == toID &&
            e->toID == fromID)
            return true;
    }

    return false;
}
