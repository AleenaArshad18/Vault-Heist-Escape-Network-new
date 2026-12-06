
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cmath>
#include <string>
#include "LevelManager.h"
#include "AlgorithmRunner.h"
#include "GameHelper.h"
#include "ScoutDistricts.h"
#include "ScoreManager.h"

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
        sf::VideoMode(GameHelper::WINDOW_W, GameHelper::WINDOW_H),
        "VAULT HEIST | ESCAPE NETWORK",
        sf::Style::Titlebar | sf::Style::Close
    );

    window.setFramerateLimit(60);

    // ----------------------------------------------------
    // BACKGROUND MUSIC
    // ----------------------------------------------------

    sf::Music christmasMusic;

    if (christmasMusic.openFromFile(
        "assets/audio/jingle_bells.ogg"))
    {
        christmasMusic.setLoop(true);
        christmasMusic.setVolume(35.f);
        christmasMusic.play();
    }

    // ----------------------------------------------------
    // FONT
    // ----------------------------------------------------

    sf::Font font;

    bool fontLoaded = font.loadFromFile(
        "C:/Windows/Fonts/georgiab.ttf"
    );

    if (!fontLoaded)
    {
        fontLoaded = font.loadFromFile(
            "C:/Windows/Fonts/arial.ttf"
        );
    }

    // ----------------------------------------------------
    // BACKGROUND IMAGE
    // ----------------------------------------------------

    sf::Texture backgroundTexture;
    sf::Sprite backgroundSprite;

    bool backgroundLoaded =
        backgroundTexture.loadFromFile(
            "assets/winter_bg.png"
        );

    if (backgroundLoaded)
    {
        backgroundSprite.setTexture(backgroundTexture);

        backgroundSprite.setScale(
            (float)GameHelper::WINDOW_W / backgroundTexture.getSize().x,
            (float)GameHelper::WINDOW_H / backgroundTexture.getSize().y
        );
    }

    // ----------------------------------------------------
    // CHARACTER SPRITES
    // ----------------------------------------------------

    sf::Texture walkTexture;
    sf::Texture idleTexture;

    bool walkLoaded = walkTexture.loadFromFile(
        "assets/characters/GraveRobber_walk.png"
    );

    bool idleLoaded = idleTexture.loadFromFile(
        "assets/characters/GraveRobber_idle.png"
    );

    sf::Sprite character;

    // ----------------------------------------------------
    // LEVEL AND GRAPH
    // ----------------------------------------------------

    LevelManager levels;

    int mission = 1;

    levels.loadMission(mission);

    const Graph* graph = levels.getCurrentGraph();

    int currentVertex = 0;
    int previousVertex = -1;

    // No vector: use a fixed array for visited vertices.
    int visited[100];
    int visitedCount = 0;

    sf::Vector2f actorPos;
    sf::Vector2f moveStart;
    sf::Vector2f moveEnd;

    bool travelling = false;

    float moveTime = 0.f;
    float moveDuration = 0.48f;

    float animTime = 0.f;

    int walkFrame = 0;
    int idleFrame = 0;

    bool faceLeft = false;

    // ----------------------------------------------------
    // ALGORITHM EXECUTION
    // ----------------------------------------------------

    std::string status =
        "Choose a connected district and leave your trail in the snow.";

    EventRecorder algorithmEvents;
    AlgorithmRunner algorithmRunner;

    ScoutDistricts scout;
    ScoreManager scoreManager;

    bool scoutRingActive = false;
    float scoutRingTime = 0.f;
    sf::Vector2f scoutRingPosition;

    float scoutFlashTimer[10] = {};

    int eventStep = -1;

    bool algorithmRan = false;

    std::string algorithmSummary =
        "Press F5 to run this mission's algorithm; F6 steps through events.";

    // ----------------------------------------------------
    // LEVEL 1: QUIZ VARIABLES
    // ----------------------------------------------------

    int mapQuestion = 0;
    int mapCorrectAnswers = 0;

    bool mapQuizStarted = false;
    bool mapQuestionAnswered = false;
    bool mapQuizComplete = false;

    std::string mapFeedback =
        "Explore the city, then press F5 to begin.";

    // ----------------------------------------------------
    // LEVEL 1: QUIZ QUESTIONS
    // ----------------------------------------------------

    auto getMapQuestion = [&](int q) -> std::string
        {
            if (q == 0)
                return "What is the degree of Vault?";

            if (q == 1)
                return "Which districts neighbour Bank?";

            if (q == 2)
                return "What is Matrix[Vault][Airport]?";

            if (q == 3)
                return "What is the weight of the direct edge between Museum and Airport?";

            return "Which representation stores each vertex's neighbours?";
        };

    auto getMapOption = [&](int q, int option) -> std::string
        {
            if (q == 0)
            {
                if (option == 1) return "2";
                if (option == 2) return "3";
                if (option == 3) return "4";
                return "5";
            }

            if (q == 1)
            {
                if (option == 1) return "Vault and Airport";
                if (option == 2) return "Vault and Safehouse";
                if (option == 3) return "Airport and Museum";
                return "Vault and Museum";
            }

            if (q == 2)
            {
                if (option == 1) return "0";
                if (option == 2) return "1";
                if (option == 3) return "4";
                return "5";
            }

            if (q == 3)
            {
                if (option == 1) return "1";
                if (option == 2) return "2";
                if (option == 3) return "3";
                return "4";
            }

            if (option == 1) return "Adjacency matrix";
            if (option == 2) return "Adjacency list";
            if (option == 3) return "Edge list";

            return "Degree table";
        };

    auto getMapCorrectOption = [&](int q) -> int
        {
            if (q == 0) return 2;
            if (q == 1) return 2;
            if (q == 2) return 3;
            if (q == 3) return 1;

            return 2;
        };

    auto getMapExplanation = [&](int q) -> std::string
        {
            if (q == 0)
                return "Vault connects to Bank, Airport and Museum.";

            if (q == 1)
                return "Bank connects to Vault and Safehouse.";

            if (q == 2)
                return "The Vault-Airport edge has weight 4.";

            if (q == 3)
                return "Airport and Museum are directly connected by an edge with weight 1.";

            return "An adjacency list stores each vertex's neighbours.";
        };

    // ----------------------------------------------------
    // FIND VERTEX BY ID
    // ----------------------------------------------------

    auto getVertex = [&](int id) -> const ::Vertex*
        {
            if (!graph)
                return nullptr;

            for (int i = 0; i < graph->getVertexCount(); i++)
            {
                const ::Vertex* v = graph->getVertexAt(i);

                if (v && v->id == id)
                    return v;
            }

            return nullptr;
        };

    // ----------------------------------------------------
    // FIND SCREEN POSITION OF A VERTEX
    // ----------------------------------------------------

    auto screenPos = [&](const ::Vertex* v) -> sf::Vector2f
        {
            if (!v || !graph || graph->getVertexCount() == 0)
                return sf::Vector2f(GameHelper::GRAPH_LEFT, GameHelper::GRAPH_TOP);

            const ::Vertex* first = graph->getVertexAt(0);

            float minX = first->x;
            float maxX = first->x;
            float minY = first->y;
            float maxY = first->y;

            for (int i = 1; i < graph->getVertexCount(); i++)
            {
                const ::Vertex* current = graph->getVertexAt(i);

                if (!current)
                    continue;

                minX = GameHelper::minFloat(minX, current->x);
                maxX = GameHelper::maxFloat(maxX, current->x);

                minY = GameHelper::minFloat(minY, current->y);
                maxY = GameHelper::maxFloat(maxY, current->y);
            }

            return GameHelper::mapPoint(*v, minX, maxX, minY, maxY);
        };

    // ----------------------------------------------------
    // RESET MISSION
    // ----------------------------------------------------

    auto resetMission = [&]()
        {
            levels.loadMission(mission);

            graph = levels.getCurrentGraph();

            if (mission == 2)
            {
                scout.start(graph, 1);

                scoreManager.startMission(
                    2,
                    false,
                    true,
                    0
                );

                scoutRingActive = false;
                scoutRingTime = 0.f;

                for (int i = 0; i < 10; i++)
                    scoutFlashTimer[i] = 0.f;
            }

            currentVertex = 0;
            previousVertex = -1;

            visitedCount = 0;
            visited[visitedCount++] = currentVertex;

            travelling = false;
            moveTime = 0.f;

            const ::Vertex* start = getVertex(currentVertex);

            actorPos = screenPos(start);

            status =
                "Fresh snowfall. Find the connected route out of the Vault.";

            algorithmEvents.clear();

            eventStep = -1;
            algorithmRan = false;

            algorithmSummary =
                "Press F5 to run this mission's algorithm; F6 steps through events.";

            // Reset Mission 1 quiz.
            mapQuestion = 0;
            mapCorrectAnswers = 0;

            mapQuizStarted = false;
            mapQuestionAnswered = false;
            mapQuizComplete = false;

            mapFeedback =
                "Explore the city, then press F5 to begin.";
        };

    auto nextScoutStage = [&]()
        {
            int nextStage = scout.getStage() + 1;

            if (nextStage > 4)
                return;

            if (nextStage == 3)
            {
                levels.loadScoutMapB();
                graph = levels.getCurrentGraph();

                scout.changeStage(3, graph);
            }
            else if (nextStage == 4)
            {
                levels.loadMission(2);
                graph = levels.getCurrentGraph();

                scout.changeStage(4, graph);
            }
            else
            {
                scout.changeStage(nextStage, graph);
            }

            currentVertex = 0;
            previousVertex = -1;
            visitedCount = 0;

            travelling = false;
            moveTime = 0.f;

            actorPos = screenPos(getVertex(0));

            status = "Stage started. Follow the algorithm rules.";
        };

    // ----------------------------------------------------
    // DRAW TEXT
    // ----------------------------------------------------

    auto drawText = [&](
        const std::string& s,
        unsigned size,
        sf::Vector2f p,
        sf::Color c = sf::Color::White
        )
        {
            if (!fontLoaded)
                return;

            sf::Text t(s, font, size);

            t.setStyle(sf::Text::Bold);
            t.setOutlineThickness(0.7f);
            t.setOutlineColor(sf::Color(4, 14, 27, 220));

            t.setPosition(p);
            t.setFillColor(c);

            window.draw(t);
        };

    // ----------------------------------------------------
    // DRAW WRAPPED TEXT
    // Replaces stringstream-based wrapping.
    // ----------------------------------------------------

    auto drawWrappedText = [&](
        const std::string& content,
        unsigned size,
        float x,
        float y,
        int maxCharacters,
        float lineGap,
        sf::Color color
        )
        {
            std::string line;
            std::string word;

            for (int i = 0; i <= (int)content.size(); i++)
            {
                char ch = ' ';

                if (i < (int)content.size())
                    ch = content[i];

                if (ch != ' ' && ch != '\n' && i < (int)content.size())
                {
                    word += ch;
                }
                else
                {
                    if (!word.empty())
                    {
                        if (!line.empty() &&
                            (int)(line.size() + word.size() + 1) > maxCharacters)
                        {
                            drawText(line, size, sf::Vector2f(x, y), color);

                            y += lineGap;
                            line.clear();
                        }

                        if (!line.empty())
                            line += " ";

                        line += word;
                        word.clear();
                    }

                    if (ch == '\n')
                    {
                        if (!line.empty())
                        {
                            drawText(line, size, sf::Vector2f(x, y), color);
                            line.clear();
                        }

                        y += lineGap;
                    }
                }
            }

            if (!line.empty())
                drawText(line, size, sf::Vector2f(x, y), color);
        };

    // ----------------------------------------------------
    // CHECK IF A VERTEX WAS VISITED
    // ----------------------------------------------------

    auto wasVisited = [&](int id) -> bool
        {
            for (int i = 0; i < visitedCount; i++)
            {
                if (visited[i] == id)
                    return true;
            }

            return false;
        };

    // ----------------------------------------------------
    // MOVE CHARACTER TO A CONNECTED VERTEX
    // ----------------------------------------------------

    auto moveToVertex = [&](int targetID)
        {
            if (travelling)
                return;

            const ::Vertex* target = getVertex(targetID);

            if (!target || targetID == currentVertex)
                return;

            if (!GameHelper::edgeAllows(graph, currentVertex, targetID))
            {
                status =
                    "No permitted street connects in that direction.";

                return;
            }

            previousVertex = currentVertex;
            currentVertex = targetID;

            if (!wasVisited(currentVertex) && visitedCount < 100)
            {
                visited[visitedCount++] = currentVertex;
            }

            moveStart = actorPos;
            moveEnd = screenPos(target);

            moveTime = 0.f;
            travelling = true;

            faceLeft = moveEnd.x < moveStart.x;

            status =
                "Traversing edge: " +
                std::to_string(previousVertex) +
                " -> " +
                std::to_string(currentVertex) +
                ".";
        };

    // ----------------------------------------------------
    // MOVEMENT USING ARROW KEYS OR WASD
    // ----------------------------------------------------

    auto moveInDirection = [&](int dx, int dy)
        {
            if (!graph || travelling)
                return;

            // Mission 2 restrictions:
            // No manual movement during Stage 4 or component flooding.
            if (mission == 2 &&
                (scout.getStage() == 4 || scout.isFloodRunning()))
            {
                return;
            }

            const ::Vertex* current = getVertex(currentVertex);

            if (!current)
                return;

            const ::Vertex* best = nullptr;

            float bestScore = 1.0e30f;

            for (int i = 0; i < graph->getVertexCount(); i++)
            {
                const ::Vertex* candidate = graph->getVertexAt(i);

                if (!candidate || candidate->id == currentVertex)
                    continue;

                if (!GameHelper::edgeAllows(graph, currentVertex, candidate->id))
                    continue;

                float vx = candidate->x - current->x;
                float vy = candidate->y - current->y;

                if (dx < 0 && vx >= 0) continue;
                if (dx > 0 && vx <= 0) continue;

                if (dy < 0 && vy >= 0) continue;
                if (dy > 0 && vy <= 0) continue;

                float score = vx * vx + vy * vy;

                if (score < bestScore)
                {
                    bestScore = score;
                    best = candidate;
                }
            }

            if (best)
                moveToVertex(best->id);
            else
                status = "No connected district in that direction.";
        };

    // ----------------------------------------------------
    // INITIALIZE MISSION
    // ----------------------------------------------------

    resetMission();

    sf::Clock clock;

    // ====================================================
    // MAIN GAME LOOP
    // ====================================================

    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();

        if (dt > 0.04f)
            dt = 0.04f;

        sf::Event event;

        // =================================================
        // EVENTS
        // =================================================

        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed)
            {
                // -----------------------------------------
                // EXIT
                // -----------------------------------------

                if (event.key.code == sf::Keyboard::Escape)
                    window.close();

                // -----------------------------------------
                // RESTART
                // -----------------------------------------

                if (event.key.code == sf::Keyboard::R)
                    resetMission();

                // -----------------------------------------
                // F5: START QUIZ OR RUN ALGORITHM
                // -----------------------------------------

                if (event.key.code == sf::Keyboard::F5 &&
                    mission != 2)
                {
                    if (mission == 1)
                    {
                        mapQuestion = 0;
                        mapCorrectAnswers = 0;

                        mapQuizStarted = true;
                        mapQuestionAnswered = false;
                        mapQuizComplete = false;

                        mapFeedback =
                            "Select your answer using keys 1-4.";

                        status = "City Knowledge Check started.";
                    }
                    else
                    {
                        algorithmRan = algorithmRunner.run(
                            *graph,
                            mission,
                            algorithmEvents,
                            algorithmSummary
                        );

                        eventStep = -1;
                        status = algorithmSummary;
                    }
                }

                // -----------------------------------------
                // LEVEL 1: ANSWER SELECTION
                // -----------------------------------------

                if (mission == 1 &&
                    mapQuizStarted &&
                    !mapQuestionAnswered &&
                    !mapQuizComplete)
                {
                    int selectedOption = 0;

                    if (event.key.code == sf::Keyboard::Num1)
                        selectedOption = 1;

                    else if (event.key.code == sf::Keyboard::Num2)
                        selectedOption = 2;

                    else if (event.key.code == sf::Keyboard::Num3)
                        selectedOption = 3;

                    else if (event.key.code == sf::Keyboard::Num4)
                        selectedOption = 4;

                    if (selectedOption != 0)
                    {
                        if (selectedOption ==
                            getMapCorrectOption(mapQuestion))
                        {
                            mapCorrectAnswers++;

                            mapFeedback =
                                "CORRECT! " +
                                getMapExplanation(mapQuestion);
                        }
                        else
                        {
                            mapFeedback =
                                "INCORRECT! " +
                                getMapExplanation(mapQuestion);
                        }

                        mapQuestionAnswered = true;
                    }
                }

                // -----------------------------------------
                // LEVEL 1: NEXT QUESTION
                // -----------------------------------------

                if (mission == 1 &&
                    mapQuizStarted &&
                    mapQuestionAnswered &&
                    event.key.code == sf::Keyboard::Enter)
                {
                    if (mapQuestion == 4)
                    {
                        mapQuizComplete = true;

                        mapFeedback =
                            "Knowledge Check completed!";
                    }
                    else
                    {
                        mapQuestion++;

                        mapQuestionAnswered = false;

                        mapFeedback =
                            "Select your answer using keys 1-4.";
                    }
                }

                // -----------------------------------------
                // F6: STEP THROUGH ALGORITHM EVENTS
                // Missions 2-10 only.
                // -----------------------------------------

                if (event.key.code == sf::Keyboard::F6 &&
                    mission != 1 &&
                    mission != 2 &&
                    algorithmEvents.getEventCount() > 0)
                {
                    if (eventStep + 1 <
                        algorithmEvents.getEventCount())
                    {
                        eventStep++;
                    }

                    const AlgorithmEvent* e =
                        algorithmEvents.getEventAt(eventStep);

                    if (e)
                    {
                        status =
                            "Step " +
                            std::to_string(eventStep + 1) +
                            "/" +
                            std::to_string(
                                algorithmEvents.getEventCount()
                            ) +
                            ": " +
                            e->message;
                    }
                }

                // -----------------------------------------
                // CHARACTER MOVEMENT
                // -----------------------------------------


// -----------------------------------------
// MISSION 2: SCOUT THE DISTRICTS CONTROLS
// -----------------------------------------

                if (mission == 2)
                {
                    // SPACE: Scout the district nearest to the player.
                    if (event.key.code == sf::Keyboard::Space)
                    {
                        if (!travelling && !scout.isFloodRunning() &&
                            !scout.isWaitingForComponentAnswer() &&
                            !scout.isStageComplete())
                        {
                            int nearestID = -1;
                            float nearestDistance = 34.f;

                            for (int i = 0;
                                graph && i < graph->getVertexCount();
                                i++)
                            {
                                const ::Vertex* v = graph->getVertexAt(i);

                                if (!v)
                                    continue;

                                float d = GameHelper::distance(
                                    actorPos,
                                    screenPos(v)
                                );

                                if (d < nearestDistance)
                                {
                                    nearestDistance = d;
                                    nearestID = v->id;
                                }
                            }

                            if (nearestID == -1)
                            {
                                status = "Stand on a district, then press SPACE.";
                            }
                            else
                            {
                                bool valid = scout.scout(nearestID);

                                if (valid)
                                {
                                    const ::Vertex* v = getVertex(nearestID);

                                    if (v)
                                    {
                                        scoutRingPosition = screenPos(v);
                                        scoutRingTime = 0.f;
                                        scoutRingActive = true;
                                    }

                                    status = "District successfully scouted.";
                                }
                                else
                                {
                                    if (nearestID >= 0 && nearestID < 10)
                                        scoutFlashTimer[nearestID] = 0.75f;

                                    if (scout.getStage() == 1)
                                        status = "Incorrect. Scout the FRONT of the queue.";

                                    else if (scout.getStage() == 2)
                                        status = "Incorrect. Choose the lowest unvisited neighbour.";

                                    else if (scout.getStage() == 3)
                                        status = "This district already belongs to a component.";
                                }
                            }
                        }
                    }

                    // B: Backtrack during DFS.
                    if (event.key.code == sf::Keyboard::B &&
                        scout.getStage() == 2 &&
                        !travelling)
                    {
                        int oldTop = scout.getCurrentNode();

                        if (scout.backtrack())
                        {
                            int newTop = scout.getCurrentNode();

                            if (newTop >= 0 && newTop != oldTop)
                                moveToVertex(newTop);

                            status =
                                "Backtracked. The finished node has been removed from the stack.";
                        }
                        else
                        {
                            status =
                                "You cannot backtrack while an unvisited neighbour remains.";
                        }
                    }

                    // Stage 3: Answer the number of connected components.
                    if (scout.getStage() == 3 &&
                        scout.isWaitingForComponentAnswer())
                    {
                        int answer = 0;

                        if (event.key.code == sf::Keyboard::Num1) answer = 1;
                        if (event.key.code == sf::Keyboard::Num2) answer = 2;
                        if (event.key.code == sf::Keyboard::Num3) answer = 3;
                        if (event.key.code == sf::Keyboard::Num4) answer = 4;
                        if (event.key.code == sf::Keyboard::Num5) answer = 5;

                        if (answer != 0)
                        {
                            if (scout.answerComponents(answer))
                                status = "Correct! You found all three connected components.";
                            else
                                status = "Incorrect component count. Try again.";
                        }
                    }

                    // Stage 4: Classify the DFS edge.
                    if (scout.getStage() == 4 &&
                        !scout.isStageComplete() &&
                        !travelling)
                    {
                        int answer = 0;

                        if (event.key.code == sf::Keyboard::Num1) answer = 1;
                        if (event.key.code == sf::Keyboard::Num2) answer = 2;
                        if (event.key.code == sf::Keyboard::Num3) answer = 3;

                        if (answer != 0)
                        {
                            if (scout.answerCycle(answer))
                            {
                                if (scout.isStageComplete())
                                {
                                    status = "Cycle confirmed!";
                                }
                                else
                                {
                                    const ScoutDistricts::CycleCheck* check =
                                        scout.getCurrentCheck();

                                    if (check && check->current != currentVertex)
                                        moveToVertex(check->current);

                                    status =
                                        "Correct classification. Continue to the next road.";
                                }
                            }
                            else
                            {
                                status =
                                    "Incorrect classification. Check the neighbour and parent.";
                            }
                        }
                    }

                    // ENTER: Continue to the next stage.
                    if (event.key.code == sf::Keyboard::Enter &&
                        scout.isStageComplete())
                    {
                        if (scout.getStage() < 4)
                        {
                            nextScoutStage();
                        }
                        else
                        {
                            int totalMistakes =
                                scout.getMistakes(1) +
                                scout.getMistakes(2) +
                                scout.getMistakes(3) +
                                scout.getMistakes(4);

                            int finalStars = 1;

                            if (totalMistakes == 0)
                                finalStars = 3;
                            else if (totalMistakes <= 2)
                                finalStars = 2;

                            scoreManager.completeMissionWithStars(finalStars);

                            status = "SCOUT THE DISTRICTS COMPLETE!";
                        }
                    }
                }


                if (event.key.code == sf::Keyboard::Up ||
                    event.key.code == sf::Keyboard::W)
                {
                    moveInDirection(0, -1);
                }

                if (event.key.code == sf::Keyboard::Down ||
                    event.key.code == sf::Keyboard::S)
                {
                    moveInDirection(0, 1);
                }

                if (event.key.code == sf::Keyboard::Left ||
                    event.key.code == sf::Keyboard::A)
                {
                    moveInDirection(-1, 0);
                }

                if (event.key.code == sf::Keyboard::Right ||
                    event.key.code == sf::Keyboard::D)
                {
                    moveInDirection(1, 0);
                }

                // -----------------------------------------
                // CHANGE MISSION WITH PAGE UP / PAGE DOWN
                // -----------------------------------------

                if (event.key.code == sf::Keyboard::PageDown &&
                    mission < levels.getMissionCount())
                {
                    mission++;
                    resetMission();
                }

                if (event.key.code == sf::Keyboard::PageUp &&
                    mission > 1)
                {
                    mission--;
                    resetMission();
                }

                // -----------------------------------------
                // NUMBER KEYS TO CHANGE MISSION
                // Disabled while Mission 1 quiz is active.
                // -----------------------------------------

                if (mission != 2 &&
                    !(mission == 1 && mapQuizStarted) &&
                    event.key.code >= sf::Keyboard::Num1 &&
                    event.key.code <= sf::Keyboard::Num9)
                {
                    int n =
                        int(event.key.code) -
                        int(sf::Keyboard::Num1) + 1;

                    if (n <= levels.getMissionCount())
                    {
                        mission = n;
                        resetMission();
                    }
                }

                if (mission != 2 &&
                    !(mission == 1 && mapQuizStarted) &&
                    event.key.code == sf::Keyboard::Num0 &&
                    levels.getMissionCount() >= 10)
                {
                    mission = 10;
                    resetMission();
                }
            }

            // =================================================
            // MOUSE CLICK MOVEMENT
            // =================================================

            if (mission != 2 &&
                event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left &&
                !travelling)
            {
                sf::Vector2f mouse(
                    (float)event.mouseButton.x,
                    (float)event.mouseButton.y
                );

                for (int i = 0;
                    graph && i < graph->getVertexCount();
                    i++)
                {
                    const ::Vertex* v = graph->getVertexAt(i);

                    if (!v)
                        continue;

                    sf::Vector2f p = screenPos(v);

                    if (GameHelper::distance(mouse, p) <= GameHelper::NODE_RADIUS + 8.f)
                    {
                        if (v->id == currentVertex)
                        {
                            status =
                                "You are already at this district.";

                            break;
                        }

                        if (!GameHelper::edgeAllows(
                            graph,
                            currentVertex,
                            v->id
                        ))
                        {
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

        // =================================================
        // CHARACTER ANIMATION
        // =================================================


// ====================================================
// MISSION 2: UPDATE SCOUTING CONTROLLER
// ====================================================

        if (mission == 2)
        {
            scout.update(dt);

            if (scoutRingActive)
            {
                scoutRingTime += dt;

                if (scoutRingTime >= 0.9f)
                    scoutRingActive = false;
            }

            for (int i = 0; i < 10; i++)
            {
                if (scoutFlashTimer[i] > 0.f)
                {
                    scoutFlashTimer[i] -= dt;

                    if (scoutFlashTimer[i] < 0.f)
                        scoutFlashTimer[i] = 0.f;
                }
            }
        }


        if (travelling)
        {
            moveTime += dt;

            float t = moveTime / moveDuration;

            if (t > 1.f)
                t = 1.f;

            t = t * t * (3.f - 2.f * t);

            actorPos =
                moveStart + (moveEnd - moveStart) * t;

            animTime += dt;

            if (animTime >= 0.095f)
            {
                animTime = 0.f;
                walkFrame = (walkFrame + 1) % 6;
            }

            if (moveTime >= moveDuration)
            {
                travelling = false;

                actorPos = moveEnd;

                status =
                    "Arrived at district " +
                    std::to_string(currentVertex) +
                    ". Choose the next legal edge.";
            }
        }
        else
        {
            animTime += dt;

            if (animTime >= 0.22f)
            {
                animTime = 0.f;
                idleFrame = (idleFrame + 1) % 4;
            }
        }

        // =================================================
        // DRAWING
        // =================================================

        window.clear(GameHelper::INK);

        // -------------------------------------------------
        // BACKGROUND
        // -------------------------------------------------

        if (backgroundLoaded)
        {
            window.draw(backgroundSprite);
        }
        else
        {
            window.clear(sf::Color(8, 13, 25));

            sf::CircleShape moon(78.f);

            moon.setPosition(760.f, 150.f);
            moon.setFillColor(sf::Color(35, 55, 83, 100));

            window.draw(moon);

            // Distant skyline.
            for (int i = 0; i < 18; i++)
            {
                float w = 42.f + (i % 4) * 17.f;
                float h = 150.f + (i % 6) * 42.f;

                sf::RectangleShape building(
                    sf::Vector2f(w, h)
                );

                building.setPosition(
                    i * 56.f,
                    684.f - h
                );

                building.setFillColor(
                    sf::Color(
                        12 + (i % 3) * 3,
                        22 + (i % 4) * 3,
                        39 + (i % 3) * 5
                    )
                );

                window.draw(building);

                for (int j = 0; j < 4; j++)
                {
                    sf::RectangleShape light(
                        sf::Vector2f(4.f, 8.f)
                    );

                    light.setPosition(
                        i * 56.f + 9.f + (j % 2) * 13.f,
                        684.f - h + 18.f + j * 24.f
                    );

                    light.setFillColor(
                        sf::Color(52, 190, 205, 105)
                    );

                    window.draw(light);
                }
            }

            sf::RectangleShape road(
                sf::Vector2f(950.f, 78.f)
            );

            road.setPosition(0.f, 606.f);
            road.setFillColor(sf::Color(8, 12, 20, 230));

            window.draw(road);

            for (int i = 0; i < 16; i++)
            {
                sf::RectangleShape dash(
                    sf::Vector2f(28.f, 3.f)
                );

                dash.setPosition(i * 62.f, 644.f);

                dash.setFillColor(
                    sf::Color(70, 190, 205, 110)
                );

                window.draw(dash);
            }
        }

        // -------------------------------------------------
        // GRAPH STAGE
        // -------------------------------------------------

        sf::RectangleShape graphStage(
            sf::Vector2f(950.f, GameHelper::WINDOW_H - 148.f)
        );

        graphStage.setPosition(0.f, 112.f);
        graphStage.setFillColor(sf::Color(5, 18, 35, 205));
        graphStage.setOutlineThickness(2.f);
        graphStage.setOutlineColor(
            sf::Color(210, 235, 255, 120)
        );

        window.draw(graphStage);

        sf::RectangleShape graphRail(
            sf::Vector2f(5.f, GameHelper::WINDOW_H - 148.f)
        );

        graphRail.setPosition(944.f, 112.f);
        graphRail.setFillColor(sf::Color(190, 42, 62, 235));

        window.draw(graphRail);

        // -------------------------------------------------
        // HEADER
        // -------------------------------------------------

        sf::RectangleShape header(
            sf::Vector2f((float)GameHelper::WINDOW_W, 112.f)
        );

        header.setFillColor(
            sf::Color(7, 12, 20, 242)
        );

        window.draw(header);

        // -------------------------------------------------
        // SIDEBAR
        // -------------------------------------------------

        sf::RectangleShape sidebar(
            sf::Vector2f(330.f, GameHelper::WINDOW_H - 112.f)
        );

        sidebar.setPosition(950.f, 112.f);
        sidebar.setFillColor(sf::Color(7, 20, 38, 246));
        sidebar.setOutlineThickness(2.f);
        sidebar.setOutlineColor(
            sf::Color(235, 241, 255, 220)
        );

        window.draw(sidebar);

        sf::RectangleShape sidebarTop(
            sf::Vector2f(330.f, 8.f)
        );

        sidebarTop.setPosition(950.f, 112.f);
        sidebarTop.setFillColor(sf::Color(190, 42, 62));

        window.draw(sidebarTop);

        // -------------------------------------------------
        // SNOWFLAKE DECORATION
        // -------------------------------------------------

        for (int i = 0; i < 5; i++)
        {
            sf::CircleShape flake(2.2f);

            flake.setPosition(
                1235.f + i * 9.f,
                139.f + (i % 2) * 5.f
            );

            flake.setFillColor(
                sf::Color(230, 247, 255, 230)
            );

            window.draw(flake);
        }

        sf::Vertex flakeLines[] =
        {
            sf::Vertex(
                sf::Vector2f(1247.f, 164.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1261.f, 164.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1254.f, 157.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1254.f, 171.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1249.f, 159.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1259.f, 169.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1249.f, 169.f),
                sf::Color(225, 245, 255)
            ),
            sf::Vertex(
                sf::Vector2f(1259.f, 159.f),
                sf::Color(225, 245, 255)
            )
        };

        window.draw(flakeLines, 8, sf::Lines);

        sf::CircleShape holly(5.f);

        holly.setPosition(1218.f, 157.f);
        holly.setFillColor(sf::Color(190, 42, 62));

        window.draw(holly);

        // -------------------------------------------------
        // MISSION HEADER TEXT
        // -------------------------------------------------

        const MissionInfo* info =
            levels.getMissionInfo(mission);

        drawText(
            "FROSTBOUND HEIST  /  THE WINTER ESCAPE NETWORK",
            27,
            sf::Vector2f(28.f, 12.f),
            GameHelper::GOLD
        );

        sf::RectangleShape headerRule(
            sf::Vector2f(500.f, 2.f)
        );

        headerRule.setPosition(30.f, 106.f);
        headerRule.setFillColor(
            sf::Color(151, 219, 242, 170)
        );

        window.draw(headerRule);

        drawText(
            "WINTER ACT " +
            std::to_string(info ? info->actNumber : 1) +
            "   MISSION " +
            std::to_string(mission) +
            " / 10",
            16,
            sf::Vector2f(30.f, 52.f),
            GameHelper::CYAN
        );

        drawText(
            info ? info->title : "Graph Mission",
            24,
            sf::Vector2f(30.f, 73.f)
        );

        // =================================================
        // DRAW GRAPH EDGES
        // =================================================

        for (int i = 0;
            graph && i < graph->getEdgeCount();
            i++)
        {
            const Edge* e = graph->getEdgeAt(i);

            if (!e)
                continue;

            const ::Vertex* a = getVertex(e->fromID);
            const ::Vertex* b = getVertex(e->toID);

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

            sf::Vertex line[2] =
            {
                sf::Vertex(
                    p,
                    used
                    ? sf::Color(255, 218, 145)
                    : sf::Color(185, 235, 255)
                ),

                sf::Vertex(
                    q,
                    used
                    ? sf::Color(255, 218, 145)
                    : sf::Color(185, 235, 255)
                )
            };

            window.draw(line, 2, sf::Lines);

            sf::Vector2f mid = (p + q) * 0.5f;

            sf::CircleShape labelBG(13.f);

            labelBG.setOrigin(13.f, 13.f);
            labelBG.setPosition(mid);
            labelBG.setFillColor(
                sf::Color(5, 19, 35, 245)
            );

            labelBG.setOutlineThickness(1.f);

            labelBG.setOutlineColor(
                used
                ? sf::Color(255, 218, 145)
                : sf::Color(190, 42, 62)
            );

            window.draw(labelBG);

            std::string label =
                mission == 10
                ? "c" + std::to_string(e->capacity)
                : "w" + std::to_string(e->weight);

            drawText(
                label,
                12,
                sf::Vector2f(mid.x - 12.f, mid.y - 8.f),
                used ? GameHelper::GOLD : sf::Color(210, 222, 231)
            );

            // Directed edge arrow.
            if (e->directed)
            {
                sf::Vector2f d = q - p;

                float len = std::sqrt(
                    d.x * d.x + d.y * d.y
                );

                if (len > 1.f)
                {
                    d /= len;

                    sf::Vector2f tip =
                        q - d * (GameHelper::NODE_RADIUS + 4.f);

                    sf::Vector2f perp(-d.y, d.x);

                    sf::ConvexShape arrow;

                    arrow.setPointCount(3);

                    arrow.setPoint(0, tip);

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
                        ? GameHelper::GOLD
                        : sf::Color(230, 245, 255)
                    );

                    window.draw(arrow);
                }
            }
        }

        // =================================================
        // DRAW GRAPH VERTICES
        // =================================================



// =================================================
// DRAW SUCCESSFUL SCOUTING RING
// =================================================

        if (mission == 2 && scoutRingActive)
        {
            float t = scoutRingTime / 0.9f;

            if (t > 1.f)
                t = 1.f;

            float radius =
                GameHelper::NODE_RADIUS +
                (80.f - GameHelper::NODE_RADIUS) * t;

            sf::CircleShape ring(radius);

            ring.setOrigin(radius, radius);
            ring.setPosition(scoutRingPosition);
            ring.setFillColor(sf::Color::Transparent);

            sf::Color ringColor(
                255,
                197,
                83,
                static_cast<sf::Uint8>(255.f * (1.f - t))
            );

            ring.setOutlineColor(ringColor);
            ring.setOutlineThickness(3.f);

            window.draw(ring);
        }


        for (int i = 0;
            graph && i < graph->getVertexCount();
            i++)
        {
            const ::Vertex* v = graph->getVertexAt(i);

            if (!v)
                continue;

            sf::Vector2f p = screenPos(v);

            sf::CircleShape node(GameHelper::NODE_RADIUS);

            node.setOrigin(
                GameHelper::NODE_RADIUS,
                GameHelper::NODE_RADIUS
            );

            node.setPosition(p);

            node.setFillColor(
                v->id == currentVertex
                ? sf::Color(198, 38, 57)
                : (wasVisited(v->id)
                    ? sf::Color(127, 35, 54)
                    : sf::Color(45, 32, 49))
            );

            node.setOutlineThickness(
                v->id == currentVertex ? 5.f : 3.f
            );

            node.setOutlineColor(
                v->id == currentVertex
                ? sf::Color(255, 245, 218)
                : (wasVisited(v->id)
                    ? sf::Color(255, 205, 153)
                    : sf::Color(194, 235, 255))
            );

            window.draw(node);

            // Snow cap.
            sf::CircleShape snowCap(
                GameHelper::NODE_RADIUS - 3.f,
                30
            );

            snowCap.setOrigin(
                GameHelper::NODE_RADIUS - 3.f,
                GameHelper::NODE_RADIUS - 3.f
            );

            snowCap.setPosition(p.x, p.y - 1.f);
            snowCap.setScale(1.f, 0.48f);

            snowCap.setFillColor(
                sf::Color(235, 247, 255, 245)
            );

            window.draw(snowCap);

            sf::CircleShape snowSpark(2.4f);

            snowSpark.setPosition(
                p.x - 13.f,
                p.y - 18.f
            );

            snowSpark.setFillColor(
                sf::Color(255, 255, 255, 235)
            );

            window.draw(snowSpark);

            float nameOffset = GameHelper::maxFloat(
                20.f,
                (float)v->name.size() * 4.f
            );

            drawText(
                v->name,
                14,
                sf::Vector2f(
                    p.x - nameOffset,
                    p.y + GameHelper::NODE_RADIUS + 7.f
                ),
                wasVisited(v->id)
                ? GameHelper::CYAN
                : sf::Color(225, 233, 240)
            );

            drawText(
                std::to_string(v->id),
                13,
                sf::Vector2f(p.x - 5.f, p.y - 9.f),
                sf::Color::White
            );
        }

        // =================================================
        // CHARACTER SPRITE ANIMATION
        // =================================================

        if (walkLoaded || idleLoaded)
        {
            if (travelling && walkLoaded)
            {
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
            else if (idleLoaded)
            {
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
        else
        {
            sf::CircleShape fallback(12.f);

            fallback.setOrigin(12.f, 12.f);
            fallback.setPosition(actorPos);
            fallback.setFillColor(GameHelper::GOLD);

            window.draw(fallback);
        }

        // =================================================
        // RIGHT-HAND MISSION PANEL
        // =================================================

        drawText(
            "WINTER MISSION BRIEF",
            20,
            sf::Vector2f(978.f, 139.f),
            sf::Color(255, 224, 180)
        );

        drawText(
            info ? info->algorithmName : "Graph Algorithm",
            16,
            sf::Vector2f(978.f, 174.f),
            GameHelper::CYAN
        );

        drawText(
            "YOUR WINTER OBJECTIVE",
            14,
            sf::Vector2f(978.f, 220.f),
            sf::Color(255, 105, 122)
        );

        if (info)
        {
            drawWrappedText(
                info->instructions,
                14,
                978.f,
                246.f,
                37,
                22.f,
                sf::Color::White
            );
        }

        // -------------------------------------------------
        // ESCAPE ROUTE STATUS
        // -------------------------------------------------

        drawText(
            "ESCAPE ROUTE STATUS",
            14,
            sf::Vector2f(978.f, 370.f),
            sf::Color(255, 105, 122)
        );

        drawText(
            "Current node: " +
            std::to_string(currentVertex),
            15,
            sf::Vector2f(978.f, 397.f),
            GameHelper::CYAN
        );

        drawText(
            "Visited: " +
            std::to_string(visitedCount) +
            " / " +
            std::to_string(
                graph ? graph->getVertexCount() : 0
            ),
            15,
            sf::Vector2f(978.f, 423.f),
            GameHelper::CYAN
        );

        // =================================================
        // LEVEL 1: CITY KNOWLEDGE CHECK
        // =================================================

        if (mission == 1)
        {
            drawText(
                "CITY KNOWLEDGE CHECK",
                15,
                sf::Vector2f(978.f, 455.f),
                GameHelper::GOLD
            );

            if (!mapQuizStarted)
            {
                drawText(
                    "Explore the city first.",
                    13,
                    sf::Vector2f(978.f, 490.f),
                    GameHelper::CYAN
                );

                drawText(
                    "Press F5 to begin.",
                    13,
                    sf::Vector2f(978.f, 520.f)
                );
            }
            else if (!mapQuizComplete)
            {
                drawText(
                    "QUESTION " +
                    std::to_string(mapQuestion + 1) +
                    " / 5",
                    13,
                    sf::Vector2f(978.f, 485.f),
                    GameHelper::CYAN
                );

                drawWrappedText(
                    getMapQuestion(mapQuestion),
                    12,
                    978.f,
                    510.f,
                    37,
                    19.f,
                    sf::Color::White
                );

                for (int i = 1; i <= 4; i++)
                {
                    drawText(
                        std::to_string(i) +
                        ". " +
                        getMapOption(mapQuestion, i),
                        12,
                        sf::Vector2f(
                            978.f,
                            535.f + (i - 1) * 24.f
                        )
                    );
                }

                drawWrappedText(
                    mapFeedback,
                    10,
                    978.f,
                    635.f,
                    43,
                    15.f,
                    mapQuestionAnswered ? GameHelper::GOLD : GameHelper::CYAN
                );

                if (mapQuestionAnswered)
                {
                    drawText(
                        "Press ENTER for next question.",
                        10,
                        sf::Vector2f(978.f, 672.f),
                        GameHelper::GOLD
                    );
                }
            }
            else
            {
                drawText(
                    "KNOWLEDGE CHECK COMPLETE",
                    13,
                    sf::Vector2f(978.f, 490.f),
                    GameHelper::GOLD
                );

                drawText(
                    "Correct answers: " +
                    std::to_string(mapCorrectAnswers) +
                    " / 5",
                    15,
                    sf::Vector2f(978.f, 525.f),
                    GameHelper::CYAN
                );

                drawText(
                    "Press R to try again.",
                    12,
                    sf::Vector2f(978.f, 560.f)
                );
            }
        }

        // =================================================
        // MISSIONS 2-10: ORIGINAL ALGORITHM REPORT
        // =================================================

        else
        {
            drawText(
                "ALGORITHM EXECUTION",
                14,
                sf::Vector2f(978.f, 455.f),
                sf::Color(255, 105, 122)
            );

            drawWrappedText(
                algorithmSummary,
                12,
                978.f,
                477.f,
                37,
                18.f,
                sf::Color(215, 225, 233)
            );

            if (eventStep >= 0)
            {
                const AlgorithmEvent* e =
                    algorithmEvents.getEventAt(eventStep);

                if (e)
                {
                    drawText(
                        "Event " +
                        std::to_string(eventStep + 1) +
                        "/" +
                        std::to_string(
                            algorithmEvents.getEventCount()
                        ),
                        12,
                        sf::Vector2f(978.f, 515.f),
                        GameHelper::CYAN
                    );

                    drawWrappedText(
                        e->message,
                        11,
                        978.f,
                        535.f,
                        38,
                        16.f,
                        sf::Color(215, 225, 233)
                    );
                }
            }

            drawText(
                "FIELD REPORT",
                14,
                sf::Vector2f(978.f, 585.f),
                sf::Color(255, 105, 122)
            );

            drawWrappedText(
                status,
                12,
                978.f,
                608.f,
                37,
                18.f,
                sf::Color(215, 225, 233)
            );
        }

        // =================================================
        // FOOTER
        // =================================================

        sf::RectangleShape footer(
            sf::Vector2f((float)GameHelper::WINDOW_W, 36.f)
        );

        footer.setPosition(0.f, 684.f);

        footer.setFillColor(
            sf::Color(6, 10, 17, 245)
        );

        window.draw(footer);

        if (mission == 1)
        {
            drawText(
                "WASD / ARROWS: MOVE   |   F5: START QUIZ   |   1-4: ANSWER   |   ENTER: NEXT   |   R: RESTART   |   ESC: EXIT",
                11,
                sf::Vector2f(20.f, 694.f),
                sf::Color(155, 190, 205)
            );
        }
        else if (mission == 2)
        {
            drawText(
                "WASD / ARROWS: MOVE   |   SPACE: SCOUT   |   B: BACKTRACK   |   1-3: ANSWER   |   ENTER: NEXT STAGE   |   R: RESTART   |   ESC: EXIT",
                11,
                sf::Vector2f(20.f, 694.f),
                sf::Color(155, 190, 205)
            );
        }
        else
        {
            drawText(
                "WASD / ARROWS: MOVE   |   PAGE UP/DOWN: MISSIONS   |   F5: RUN   |   F6: STEP   |   R: RESTART   |   1-0: MISSIONS   |   ESC: EXIT",
                11,
                sf::Vector2f(20.f, 694.f),
                sf::Color(155, 190, 205)
            );
        }

        window.display();
    }

    return 0;
}
