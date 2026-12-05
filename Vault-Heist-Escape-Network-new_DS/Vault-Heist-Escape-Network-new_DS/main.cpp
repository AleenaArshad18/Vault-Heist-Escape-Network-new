#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <sstream>
#include "LevelManager.h"

namespace {
    constexpr unsigned WINDOW_W = 1280, WINDOW_H = 720;
    constexpr float GRAPH_LEFT = 105.f, GRAPH_RIGHT = 870.f;
    constexpr float GRAPH_TOP = 175.f, GRAPH_BOTTOM = 570.f;
    constexpr float NODE_RADIUS = 27.f;

    const sf::Color INK(13, 19, 29);
    const sf::Color PANEL(19, 29, 42);
    const sf::Color GOLD(255, 197, 83);
    const sf::Color CYAN(87, 220, 222);

    sf::Vector2f mapPoint(
        const Vertex& v,
        float minX,
        float maxX,
        float minY,
        float maxY
    ) {
        float x = (maxX > minX)
            ? (v.x - minX) / (maxX - minX)
            : .5f;

        float y = (maxY > minY)
            ? (v.y - minY) / (maxY - minY)
            : .5f;

        return {
            GRAPH_LEFT + 65.f + x * (GRAPH_RIGHT - GRAPH_LEFT - 130.f),
            GRAPH_TOP + 45.f + y * (GRAPH_BOTTOM - GRAPH_TOP - 90.f)
        };
    }

    float distance(sf::Vector2f a, sf::Vector2f b) {
        float x = a.x - b.x;
        float y = a.y - b.y;

        return std::sqrt(x * x + y * y);
    }

    bool edgeAllows(const Graph* graph, int fromID, int toID) {
        if (!graph)
            return false;

        for (int i = 0; i < graph->getEdgeCount(); ++i) {
            const Edge* e = graph->getEdgeAt(i);

            if (!e)
                continue;

            if (e->fromID == fromID && e->toID == toID)
                return true;

            if (!e->directed &&
                e->fromID == toID &&
                e->toID == fromID)
                return true;
        }

        return false;
    }
}

int main() {
    sf::RenderWindow window(
        sf::VideoMode(WINDOW_W, WINDOW_H),
        "VAULT HEIST | ESCAPE NETWORK",
        sf::Style::Titlebar | sf::Style::Close
    );

    window.setFramerateLimit(60);

    sf::Font font;
    bool fontLoaded = font.loadFromFile(
        "C:/Windows/Fonts/arial.ttf"
    );

    sf::Texture walkTexture, idleTexture, backgroundTexture;
    sf::Sprite backgroundSprite;
    const bool backgroundLoaded = backgroundTexture.loadFromFile("assets/winter_bg.png");
    if (backgroundLoaded) {
        backgroundSprite.setTexture(backgroundTexture);
        backgroundSprite.setScale(
            (float)WINDOW_W / backgroundTexture.getSize().x,
            (float)WINDOW_H / backgroundTexture.getSize().y
        );
    }

    const bool walkLoaded = walkTexture.loadFromFile(
        "assets/characters/GraveRobber_walk.png"
    );

    const bool idleLoaded = idleTexture.loadFromFile(
        "assets/characters/GraveRobber_idle.png"
    );

    sf::Sprite character;

    LevelManager levels;

    int mission = 1;
    levels.loadMission(mission);

    const Graph* graph = levels.getCurrentGraph();

    int currentVertex = 0;
    int previousVertex = -1;

    std::vector<int> visited;

    sf::Vector2f actorPos;
    sf::Vector2f moveStart, moveEnd;

    bool travelling = false;

    float moveTime = 0.f;
    float moveDuration = .48f;

    float animTime = 0.f;

    int walkFrame = 0;
    int idleFrame = 0;

    bool faceLeft = false;

    std::string status =
        "Select a connected district to move along a graph edge.";

    auto getVertex = [&](int id) -> const Vertex* {
        if (!graph)
            return nullptr;

        for (int i = 0; i < graph->getVertexCount(); ++i) {
            const Vertex* v = graph->getVertexAt(i);

            if (v && v->id == id)
                return v;
        }

        return nullptr;
        };

    auto bounds = [&]() {
        float minX = 0, maxX = 0;
        float minY = 0, maxY = 0;

        if (graph && graph->getVertexCount() > 0) {
            const Vertex* v = graph->getVertexAt(0);

            minX = maxX = v->x;
            minY = maxY = v->y;

            for (int i = 1; i < graph->getVertexCount(); ++i) {
                v = graph->getVertexAt(i);

                minX = std::min(minX, v->x);
                maxX = std::max(maxX, v->x);

                minY = std::min(minY, v->y);
                maxY = std::max(maxY, v->y);
            }
        }

        return std::vector<float>{
            minX, maxX, minY, maxY
        };
        };

    auto screenPos = [&](const Vertex* v) {
        auto b = bounds();

        return v
            ? mapPoint(*v, b[0], b[1], b[2], b[3])
            : sf::Vector2f(GRAPH_LEFT, GRAPH_TOP);
        };

    auto resetMission = [&]() {
        levels.loadMission(mission);

        graph = levels.getCurrentGraph();

        currentVertex = 0;
        previousVertex = -1;

        visited.clear();
        visited.push_back(currentVertex);

        travelling = false;
        moveTime = 0.f;

        const Vertex* start = getVertex(currentVertex);

        actorPos = screenPos(start);

        status =
            "Mission reset. Start at the Vault and follow the network.";
        };

    auto drawText = [&](
        const std::string& s,
        unsigned size,
        sf::Vector2f p,
        sf::Color c = sf::Color::White
        ) {
            if (!fontLoaded)
                return;

            sf::Text t(s, font, size);

            t.setPosition(p);
            t.setFillColor(c);

            window.draw(t);
        };

    auto wasVisited = [&](int id) {
        return std::find(
            visited.begin(),
            visited.end(),
            id
        ) != visited.end();
        };

    auto moveToVertex = [&](int targetID) {
        if (travelling)
            return;

        const Vertex* target = getVertex(targetID);
        if (!target || targetID == currentVertex)
            return;

        if (!edgeAllows(graph, currentVertex, targetID)) {
            status = "No permitted street connects in that direction.";
            return;
        }

        previousVertex = currentVertex;
        currentVertex = targetID;

        if (!wasVisited(currentVertex))
            visited.push_back(currentVertex);

        moveStart = actorPos;
        moveEnd = screenPos(target);
        moveTime = 0.f;
        travelling = true;
        faceLeft = moveEnd.x < moveStart.x;

        status = "Traversing edge: " + std::to_string(previousVertex) +
            " -> " + std::to_string(currentVertex) + ".";
        };

    auto moveInDirection = [&](int dx, int dy) {
        if (!graph || travelling)
            return;

        const Vertex* current = getVertex(currentVertex);
        if (!current)
            return;

        const Vertex* best = nullptr;
        float bestScore = 1.0e30f;

        for (int i = 0; i < graph->getVertexCount(); ++i) {
            const Vertex* candidate = graph->getVertexAt(i);
            if (!candidate || candidate->id == currentVertex)
                continue;
            if (!edgeAllows(graph, currentVertex, candidate->id))
                continue;

            float vx = candidate->x - current->x;
            float vy = candidate->y - current->y;

            if (dx < 0 && vx >= 0) continue;
            if (dx > 0 && vx <= 0) continue;
            if (dy < 0 && vy >= 0) continue;
            if (dy > 0 && vy <= 0) continue;

            float score = vx * vx + vy * vy;
            if (score < bestScore) {
                bestScore = score;
                best = candidate;
            }
        }

        if (best)
            moveToVertex(best->id);
        else
            status = "No connected district in that direction.";
        };

    resetMission();

    sf::Clock clock;

    while (window.isOpen()) {
        float dt = std::min(
            clock.restart().asSeconds(),
            .04f
        );

        sf::Event event;

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape)
                    window.close();

                if (event.key.code == sf::Keyboard::R)
                    resetMission();

                if (event.key.code == sf::Keyboard::Up ||
                    event.key.code == sf::Keyboard::W)
                    moveInDirection(0, -1);

                if (event.key.code == sf::Keyboard::Down ||
                    event.key.code == sf::Keyboard::S)
                    moveInDirection(0, 1);

                if (event.key.code == sf::Keyboard::Left ||
                    event.key.code == sf::Keyboard::A)
                    moveInDirection(-1, 0);

                if (event.key.code == sf::Keyboard::Right ||
                    event.key.code == sf::Keyboard::D)
                    moveInDirection(1, 0);

                if (event.key.code == sf::Keyboard::PageDown &&
                    mission < levels.getMissionCount()) {
                    ++mission;
                    resetMission();
                }

                if (event.key.code == sf::Keyboard::PageUp && mission > 1) {
                    --mission;
                    resetMission();
                }

                if (event.key.code >= sf::Keyboard::Num1 &&
                    event.key.code <= sf::Keyboard::Num9) {

                    int n =
                        int(event.key.code) -
                        int(sf::Keyboard::Num1) + 1;

                    if (n <= levels.getMissionCount()) {
                        mission = n;
                        resetMission();
                    }
                }

                if (event.key.code == sf::Keyboard::Num0 &&
                    levels.getMissionCount() >= 10) {

                    mission = 10;
                    resetMission();
                }
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left &&
                !travelling) {

                sf::Vector2f mouse(
                    (float)event.mouseButton.x,
                    (float)event.mouseButton.y
                );

                for (int i = 0;
                    graph && i < graph->getVertexCount();
                    ++i) {

                    const Vertex* v = graph->getVertexAt(i);

                    if (!v)
                        continue;

                    sf::Vector2f p = screenPos(v);

                    if (distance(mouse, p) <= NODE_RADIUS + 8.f) {

                        if (v->id == currentVertex) {
                            status =
                                "You are already at this district.";
                            break;
                        }

                        if (!edgeAllows(
                            graph,
                            currentVertex,
                            v->id
                        )) {
                            status =
                                "No permitted street connects these districts. Follow the graph edges.";
                            break;
                        }

                        moveToVertex(v->id);

                        break;
                    }
                }
            }
        }

        if (travelling) {
            moveTime += dt;

            float t = std::min(
                1.f,
                moveTime / moveDuration
            );

            t = t * t * (3.f - 2.f * t);

            actorPos =
                moveStart + (moveEnd - moveStart) * t;

            animTime += dt;

            if (animTime >= .095f) {
                animTime = 0.f;
                walkFrame = (walkFrame + 1) % 6;
            }

            if (moveTime >= moveDuration) {
                travelling = false;
                actorPos = moveEnd;

                status =
                    "Arrived at district " +
                    std::to_string(currentVertex) +
                    ". Choose the next legal edge.";
            }
        }
        else {
            animTime += dt;

            if (animTime >= .22f) {
                animTime = 0.f;
                idleFrame = (idleFrame + 1) % 4;
            }
        }

        window.clear(INK);

        // Christmas village background (assets/winter_bg.png), with a neon-city fallback.
        if (backgroundLoaded) {
            window.draw(backgroundSprite);
        }
        else {
            window.clear(sf::Color(8, 13, 25));

            sf::CircleShape moon(78.f);
            moon.setPosition(760.f, 150.f);
            moon.setFillColor(sf::Color(35, 55, 83, 100));
            window.draw(moon);

            // Distant skyline silhouettes.
            for (int i = 0; i < 18; ++i) {
                float w = 42.f + (i % 4) * 17.f;
                float h = 150.f + (i % 6) * 42.f;
                sf::RectangleShape building({ w, h });
                building.setPosition(i * 56.f, 684.f - h);
                building.setFillColor(sf::Color(12 + (i % 3) * 3, 22 + (i % 4) * 3, 39 + (i % 3) * 5));
                window.draw(building);

                for (int j = 0; j < 4; ++j) {
                    sf::RectangleShape light({ 4.f, 8.f });
                    light.setPosition(i * 56.f + 9.f + (j % 2) * 13.f, 684.f - h + 18.f + j * 24.f);
                    light.setFillColor(sf::Color(52, 190, 205, 105));
                    window.draw(light);
                }
            }

            sf::RectangleShape road({ 950.f, 78.f });
            road.setPosition(0.f, 606.f);
            road.setFillColor(sf::Color(8, 12, 20, 230));
            window.draw(road);

            for (int i = 0; i < 16; ++i) {
                sf::RectangleShape dash({ 28.f, 3.f });
                dash.setPosition(i * 62.f, 644.f);
                dash.setFillColor(sf::Color(70, 190, 205, 110));
                window.draw(dash);
            }
        }

        sf::RectangleShape header({
            (float)WINDOW_W,
            112.f
            });

        header.setFillColor(
            sf::Color(7, 12, 20, 242)
        );

        window.draw(header);

        sf::RectangleShape sidebar({
            330.f,
            WINDOW_H - 112.f
            });

        sidebar.setPosition(950.f, 112.f);
        sidebar.setFillColor(PANEL);

        window.draw(sidebar);

        const MissionInfo* info =
            levels.getMissionInfo(mission);

        drawText(
            "VAULT HEIST  /  ESCAPE NETWORK",
            27,
            { 28, 12 },
            GOLD
        );

        drawText(
            "ACT " +
            std::to_string(info ? info->actNumber : 1) +
            "   MISSION " +
            std::to_string(mission) +
            " / 10",
            16,
            { 30, 52 },
            CYAN
        );

        drawText(
            info ? info->title : "Graph Mission",
            24,
            { 30, 73 }
        );

        // Draw actual graph edges and their data.
        for (int i = 0;
            graph && i < graph->getEdgeCount();
            ++i) {

            const Edge* e = graph->getEdgeAt(i);

            if (!e)
                continue;

            const Vertex* a = getVertex(e->fromID);
            const Vertex* b = getVertex(e->toID);

            if (!a || !b)
                continue;

            sf::Vector2f p = screenPos(a);
            sf::Vector2f q = screenPos(b);

            bool used =
                (previousVertex == e->fromID &&
                    currentVertex == e->toID) ||
                (previousVertex == e->toID &&
                    currentVertex == e->fromID &&
                    !e->directed);

            sf::Vertex line[2] = {
                sf::Vertex(
                    p,
                    used ? GOLD : sf::Color(91, 119, 139)
                ),
                sf::Vertex(
                    q,
                    used ? GOLD : sf::Color(91, 119, 139)
                )
            };

            window.draw(line, 2, sf::Lines);

            sf::Vector2f mid = (p + q) * .5f;

            sf::CircleShape labelBG(13.f);

            labelBG.setOrigin(13, 13);
            labelBG.setPosition(mid);
            labelBG.setFillColor(
                sf::Color(9, 16, 25)
            );

            labelBG.setOutlineThickness(1);

            labelBG.setOutlineColor(
                used ? GOLD : sf::Color(65, 88, 106)
            );

            window.draw(labelBG);

            std::string label =
                mission == 10
                ? "c" + std::to_string(e->capacity)
                : "w" + std::to_string(e->weight);

            drawText(
                label,
                12,
                { mid.x - 12.f, mid.y - 8.f },
                used ? GOLD : sf::Color(210, 222, 231)
            );

            if (e->directed) {
                sf::Vector2f d = q - p;

                float len = std::sqrt(
                    d.x * d.x + d.y * d.y
                );

                if (len > 1) {
                    d /= len;

                    sf::Vector2f tip =
                        q - d * (NODE_RADIUS + 4);

                    sf::Vector2f perp(-d.y, d.x);

                    sf::ConvexShape arrow;

                    arrow.setPointCount(3);

                    arrow.setPoint(
                        0,
                        tip
                    );

                    arrow.setPoint(
                        1,
                        tip - d * 13.f + perp * 6.f
                    );

                    arrow.setPoint(
                        2,
                        tip - d * 13.f - perp * 6.f
                    );

                    arrow.setFillColor(
                        used
                        ? GOLD
                        : sf::Color(130, 165, 185)
                    );

                    window.draw(arrow);
                }
            }
        }

        // Draw the actual graph vertices.
        for (int i = 0;
            graph && i < graph->getVertexCount();
            ++i) {

            const Vertex* v = graph->getVertexAt(i);

            if (!v)
                continue;

            sf::Vector2f p = screenPos(v);

            sf::CircleShape node(NODE_RADIUS);

            node.setOrigin(
                NODE_RADIUS,
                NODE_RADIUS
            );

            node.setPosition(p);

            node.setFillColor(
                v->id == currentVertex
                ? sf::Color(35, 111, 119)
                : (
                    wasVisited(v->id)
                    ? sf::Color(39, 75, 83)
                    : sf::Color(27, 42, 57)
                    )
            );

            node.setOutlineThickness(
                v->id == currentVertex ? 4.f : 2.f
            );

            node.setOutlineColor(
                v->id == currentVertex
                ? GOLD
                : (
                    wasVisited(v->id)
                    ? CYAN
                    : sf::Color(102, 137, 157)
                    )
            );

            window.draw(node);

            drawText(
                v->name,
                14,
                {
                    p.x - std::max(
                        20.f,
                        (float)v->name.size() * 4.f
                    ),
                    p.y + NODE_RADIUS + 7.f
                },
                wasVisited(v->id)
                ? CYAN
                : sf::Color(225, 233, 240)
            );

            drawText(
                std::to_string(v->id),
                13,
                { p.x - 5.f, p.y - 9.f },
                sf::Color::White
            );
        }

        // Character animation follows the selected graph edge.
        if (walkLoaded || idleLoaded) {
            if (travelling && walkLoaded) {
                character.setTexture(
                    walkTexture,
                    true
                );

                character.setTextureRect(
                    sf::IntRect(
                        walkFrame * 48,
                        0,
                        48,
                        48
                    )
                );
            }
            else if (idleLoaded) {
                character.setTexture(
                    idleTexture,
                    true
                );

                character.setTextureRect(
                    sf::IntRect(
                        idleFrame * 48,
                        0,
                        48,
                        48
                    )
                );
            }

            character.setOrigin(24.f, 39.f);

            character.setScale(
                faceLeft ? -1.35f : 1.35f,
                1.35f
            );

            character.setPosition(
                actorPos.x,
                actorPos.y - 3.f
            );

            window.draw(character);
        }
        else {
            sf::CircleShape fallback(12);

            fallback.setOrigin(12, 12);
            fallback.setPosition(actorPos);
            fallback.setFillColor(GOLD);

            window.draw(fallback);
        }

        drawText(
            "MISSION INTEL",
            20,
            { 978, 139 },
            GOLD
        );

        drawText(
            info ? info->algorithmName : "Graph Algorithm",
            16,
            { 978, 174 },
            CYAN
        );

        drawText(
            "OBJECTIVE",
            14,
            { 978, 220 },
            GOLD
        );

        if (info) {
            std::istringstream words(
                info->instructions
            );

            std::string word, line;

            float y = 246.f;
            int chars = 0;

            while (words >> word) {
                if (chars + (int)word.size() > 37) {
                    drawText(
                        line,
                        14,
                        { 978, y }
                    );

                    line.clear();
                    chars = 0;
                    y += 22.f;
                }

                if (!line.empty()) {
                    line += " ";
                    ++chars;
                }

                line += word;
                chars += (int)word.size();
            }

            if (!line.empty())
                drawText(line, 14, { 978, y });
        }

        drawText(
            "NETWORK STATUS",
            14,
            { 978, 370 },
            GOLD
        );

        drawText(
            "Current node: " +
            std::to_string(currentVertex),
            15,
            { 978, 397 },
            CYAN
        );

        drawText(
            "Visited: " +
            std::to_string(visited.size()) +
            " / " +
            std::to_string(
                graph ? graph->getVertexCount() : 0
            ),
            15,
            { 978, 423 },
            CYAN
        );

        drawText(
            "Last action",
            14,
            { 978, 461 },
            GOLD
        );

        {
            std::istringstream ss(status);

            std::string word, line;

            float y = 485;
            int chars = 0;

            while (ss >> word) {
                if (chars + (int)word.size() > 37) {
                    drawText(
                        line,
                        13,
                        { 978, y },
                        sf::Color(215, 225, 233)
                    );

                    line.clear();
                    chars = 0;
                    y += 20;
                }

                if (!line.empty()) {
                    line += " ";
                    ++chars;
                }

                line += word;
                chars += (int)word.size();
            }

            if (!line.empty()) {
                drawText(
                    line,
                    13,
                    { 978, y },
                    sf::Color(215, 225, 233)
                );
            }
        }

        sf::RectangleShape footer({
            (float)WINDOW_W,
            36.f
            });

        footer.setPosition(0, 684);

        footer.setFillColor(
            sf::Color(6, 10, 17, 245)
        );

        window.draw(footer);

        drawText(
            "WASD / ARROWS: MOVE ALONG EDGES   |   "
            "PAGE UP/DOWN: CHANGE MISSION   |   "
            "R: RESTART   |   1-0: SELECT MISSION   |   ESC: EXIT",
            13,
            { 20, 694 },
            sf::Color(155, 190, 205)
        );

        window.display();
    }

    return 0;
}