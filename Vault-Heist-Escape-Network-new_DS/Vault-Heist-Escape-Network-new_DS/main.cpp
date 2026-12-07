#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cmath>
#include <string>
#include <fstream>
#include "LevelManager.h"
#include "AlgorithmRunner.h"
#include "GameHelper.h"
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

    // Separate images: menu/name screens use winter_menu.png;
    // gameplay missions use winter_bg.png.
    sf::Texture menuBackgroundTexture;
    sf::Sprite menuBackgroundSprite;
    bool menuBackgroundLoaded = menuBackgroundTexture.loadFromFile(
        "assets/winter_menu.png"
    );
    if (menuBackgroundLoaded)
    {
        menuBackgroundSprite.setTexture(menuBackgroundTexture);
        menuBackgroundSprite.setScale(
            (float)GameHelper::WINDOW_W / menuBackgroundTexture.getSize().x,
            (float)GameHelper::WINDOW_H / menuBackgroundTexture.getSize().y
        );
    }

    sf::Texture backgroundTexture;
    sf::Sprite backgroundSprite;
    bool backgroundLoaded = backgroundTexture.loadFromFile(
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

    // Main menu and persistent leaderboard
    bool inMainMenu = true;
    bool nameEntry = false;
    int menuSelection = 0; // 0 Play, 1 Instructions, 2 Leaderboard, 3 Exit
    bool showLeaderboard = false;
    bool showInstructions = false;
    int instructionScroll = 0;
    std::string playerName;
    std::string menuMessage = "Enter your name, then press ENTER to play.";
    int sessionCorrect = 0;
    bool scoreSavedForMission[11] = {};
    struct LeaderboardEntry { std::string name; int score; };
    const int MAX_LEADERBOARD_ENTRIES = 50;
    LeaderboardEntry leaderboard[MAX_LEADERBOARD_ENTRIES];
    int leaderboardCount = 0;
    auto loadLeaderboard = [&]() {
        leaderboardCount = 0;
        std::ifstream file("leaderboard.txt");
        std::string line;
        while (std::getline(file, line) && leaderboardCount < MAX_LEADERBOARD_ENTRIES) {
            std::size_t separator = line.find('|');
            if (separator == std::string::npos) continue;
            LeaderboardEntry entry;
            entry.name = line.substr(0, separator);
            entry.score = 0;
            for (std::size_t j = separator + 1; j < line.size(); ++j) {
                if (line[j] >= '0' && line[j] <= '9') entry.score = entry.score * 10 + (line[j] - '0');
                else break;
            }
            if (!entry.name.empty()) leaderboard[leaderboardCount++] = entry;
        }
        };
    auto saveLeaderboard = [&]() {
        bool found = false;
        for (int i = 0; i < leaderboardCount; ++i) {
            if (leaderboard[i].name == playerName) {
                leaderboard[i].score = sessionCorrect;
                found = true;
                break;
            }
        }
        if (!found && leaderboardCount < MAX_LEADERBOARD_ENTRIES) {
            leaderboard[leaderboardCount].name = playerName;
            leaderboard[leaderboardCount].score = sessionCorrect;
            ++leaderboardCount;
        }
        // Simple descending sort; no <algorithm> required.
        for (int i = 0; i < leaderboardCount - 1; ++i) {
            for (int j = i + 1; j < leaderboardCount; ++j) {
                if (leaderboard[j].score > leaderboard[i].score) {
                    LeaderboardEntry temp = leaderboard[i];
                    leaderboard[i] = leaderboard[j];
                    leaderboard[j] = temp;
                }
            }
        }
        std::ofstream file("leaderboard.txt", std::ios::trunc);
        for (int i = 0; i < leaderboardCount; ++i)
            file << leaderboard[i].name << "|" << leaderboard[i].score << "\n";
        };
    loadLeaderboard();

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
    // ACT 2: INTERACTIVE ALGORITHM QUIZZES (MISSIONS 3 & 4)
    // ----------------------------------------------------
    int act2Question = 0;
    int act2CorrectAnswers = 0;
    bool act2QuizStarted = false;
    bool act2QuestionAnswered = false;
    bool act2QuizComplete = false;
    std::string act2Feedback = "Press F5 to begin the mission quiz.";

    auto isActQuizMission = [&]() -> bool
        {
            return mission == 2 || mission == 3 || mission == 4 ||
                mission == 5 || mission == 6 || mission == 7 ||
                mission == 8 || mission == 9 || mission == 10;
        };

    // A mission is cleared only after every quiz question has been answered.
    // Correctness does not matter; completion does.
    auto currentMissionQuizComplete = [&]() -> bool
        {
            if (mission == 1) return mapQuizComplete;
            return act2QuizComplete;
        };

    auto getAct2Question = [&](int q) -> std::string
        {
            if (mission == 2)
            {
                const std::string a[] = {
                    "Which traversal explores neighbours level by level?",
                    "Which data structure does BFS use?",
                    "Which traversal commonly uses a stack or recursion?",
                    "What does DFS do before backtracking?",
                    "What can BFS find in an unweighted graph?"
                };
                return a[q];
            }
            if (mission == 3)
            {
                const std::string a[] = {
                    "What is Vault's starting distance?",
                    "After relaxing Vault's edges, what is Bank's distance?",
                    "Which district is next with the smallest tentative distance?",
                    "What is Museum's distance through Bank?",
                    "What is the final shortest distance to Safehouse?"
                };
                return a[q];
            }
            if (mission == 4)
            {
                const std::string a[] = {
                    "Why can Dijkstra fail on this graph?",
                    "What is Airport's distance through Bank?",
                    "What does edge relaxation do?",
                    "For 5 vertices, how many passes are needed at most?",
                    "What does the extra pass detect?"
                };
                return a[q];
            }
            if (mission == 5)
            {
                const std::string a[] = {
                    "What does Kruskal's algorithm build?",
                    "How does Kruskal choose the next edge?",
                    "Why does Kruskal skip an edge?",
                    "How many edges are in a spanning tree of 5 vertices?",
                    "What is the total weight of this mission's MST?"
                };
                return a[q];
            }
            if (mission == 6)
            {
                const std::string a[] = {
                    "What does Prim's algorithm build?",
                    "Where does Prim's algorithm begin in this mission?",
                    "Which edge may Prim add next?",
                    "What must Prim avoid when adding an edge?",
                    "What is the total weight of this mission's MST?"
                };
                return a[q];
            }
            if (mission == 7)
            {
                const std::string a[] = {
                    "What does a topological order represent?",
                    "Which vertex is initially placed in Kahn's queue?",
                    "When is a vertex added to the queue?",
                    "How many vertices should a valid ordering contain?",
                    "What does an ordering shorter than all vertices indicate?"
                };
                return a[q];
            }
            if (mission == 8)
            {
                const std::string a[] = {
                    "What is a bipartite graph?",
                    "How many groups are used in a bipartite assignment?",
                    "What must be true for every edge?",
                    "Which structure can help assign groups by traversal?",
                    "What proves a graph is not bipartite?"
                };
                return a[q];
            }
            if (mission == 9)
            {
                const std::string a[] = {
                    "What is a bridge in an undirected graph?",
                    "What is an articulation point?",
                    "Which edge is a bridge in this mission?",
                    "Which vertices are articulation points?",
                    "What happens if a bridge is removed?"
                };
                return a[q];
            }
            const std::string a[] = {
                "What does maximum flow calculate?",
                "Which vertices are source and sink?",
                "What is a residual capacity?",
                "What does Edmonds-Karp use to find augmenting paths?",
                "What is the maximum flow for this mission?"
            };
            return a[q];
        };

    auto getAct2Option = [&](int q, int option) -> std::string
        {
            if (mission == 2)
            {
                const std::string a[5][4] = {
                    {"BFS", "DFS", "Kruskal", "Dijkstra"},
                    {"Queue", "Stack", "Priority queue", "Set"},
                    {"DFS", "BFS", "Prim", "Bellman-Ford"},
                    {"Visit an unvisited neighbour as deeply as possible", "Restart from the source each time", "Sort all edges", "Choose the smallest weight globally"},
                    {"Shortest path by number of edges", "Minimum spanning tree weight", "Negative cycle detection", "Topological order"}
                };
                return a[q][option - 1];
            }
            if (mission == 3)
            {
                const std::string a[5][4] = {
                    {"4", "0", "7", "Infinity"},
                    {"7", "4", "3", "Infinity"},
                    {"Airport (7)", "Bank (4)", "Museum (8)", "Safehouse (10)"},
                    {"5", "8", "7", "10"},
                    {"8", "9", "10", "12"}
                };
                return a[q][option - 1];
            }
            if (mission == 4)
            {
                const std::string a[5][4] = {
                    {"It has a negative edge", "It only works on directed graphs", "It needs equal weights", "It has no source"},
                    {"5", "2", "4", "Infinity"},
                    {"Update a distance if a cheaper route is found", "Mark every vertex visited", "Delete the edge", "Make weights positive"},
                    {"5", "4", "3", "1"},
                    {"A reachable negative cycle", "A minimum spanning tree", "The largest edge", "Bipartiteness"}
                };
                return a[q][option - 1];
            }
            if (mission == 5)
            {
                const std::string a[5][4] = {
                    {"A minimum spanning tree", "A shortest path tree", "A topological order", "A maximum flow"},
                    {"The lightest remaining edge", "The heaviest edge", "The first edge listed", "An edge with negative weight only"},
                    {"It would create a cycle", "It is connected to the source", "It has the smallest weight", "It reaches a new vertex"},
                    {"4", "5", "6", "3"},
                    {"18", "20", "22", "24"}
                };
                return a[q][option - 1];
            }
            if (mission == 6)
            {
                const std::string a[5][4] = {
                    {"A minimum spanning tree", "A shortest path tree", "A directed acyclic graph", "A maximum flow"},
                    {"Vault (vertex 0)", "Safehouse (vertex 4)", "The highest-degree vertex", "Any edge endpoint"},
                    {"The lightest edge connecting the tree to a new vertex", "The lightest edge anywhere, even inside the tree", "The heaviest edge from the start", "Any edge to an already visited vertex"},
                    {"Creating a cycle", "Adding a new vertex", "Using a light edge", "Connecting components"},
                    {"18", "20", "22", "24"}
                };
                return a[q][option - 1];
            }
            if (mission == 7)
            {
                const std::string a[5][4] = {
                    {"An order respecting every directed prerequisite", "A shortest path", "A minimum spanning tree", "A cycle"},
                    {"Every vertex", "Only a vertex with indegree 0", "The sink only", "The highest-weight vertex"},
                    {"Its remaining indegree becomes 0", "Its degree becomes 2", "It is visited twice", "Its weight is negative"},
                    {"3", "4", "5", "6"},
                    {"The graph has a directed cycle", "The graph is bipartite", "All edges are bridges", "The graph is disconnected"}
                };
                return a[q][option - 1];
            }
            if (mission == 8)
            {
                const std::string a[5][4] = {
                    {"Vertices split into two groups; edges cross groups", "Every vertex has degree 2", "The graph has no edges", "All weights are equal"},
                    {"1", "2", "3", "5"},
                    {"Endpoints have different group colors", "Endpoints have the same color", "Every edge is directed", "Every vertex is isolated"},
                    {"BFS or DFS", "Dijkstra only", "Kruskal only", "Binary search"},
                    {"An edge joins two vertices of the same color", "There are 2 groups", "The graph has 5 vertices", "A vertex has degree 1"}
                };
                return a[q][option - 1];
            }
            if (mission == 9)
            {
                const std::string a[5][4] = {
                    {"An edge whose removal increases components", "A vertex with no neighbours", "The heaviest edge", "Any cycle edge"},
                    {"A vertex whose removal increases components", "A vertex with degree 1", "The source vertex", "Any visited vertex"},
                    {"0-1", "0-2", "1-3", "1-2"},
                    {"0 and 2", "1 and 3", "2 and 4", "0 and 4"},
                    {"The graph becomes disconnected into more components", "Nothing changes", "All weights become zero", "A cycle is created"}
                };
                return a[q][option - 1];
            }
            const std::string a[5][4] = {
                {"Largest feasible source-to-sink flow", "Shortest path length", "Number of vertices", "Minimum spanning tree weight"},
                {"Vault is source; Escape Point is sink", "Bank is source; Museum is sink", "Both are Vault", "Both are Escape Point"},
                {"Capacity remaining to send on an edge", "The original vertex degree", "The shortest distance", "The number of paths"},
                {"Breadth-first search", "Depth-first search only", "Topological sort", "Prim's algorithm"},
                {"12", "18", "23", "30"}
            };
            return a[q][option - 1];
        };

    auto getAct2CorrectOption = [&](int q) -> int
        {
            if (mission == 2) { const int a[] = { 1,1,1,1,1 }; return a[q]; }
            if (mission == 3) { const int a[] = { 2,2,1,1,3 }; return a[q]; }
            if (mission == 4) { const int a[] = { 1,2,1,2,1 }; return a[q]; }
            if (mission == 5) { const int a[] = { 1,1,1,1,3 }; return a[q]; }
            if (mission == 6) { const int a[] = { 1,1,1,1,3 }; return a[q]; }
            if (mission == 7) { const int a[] = { 1,2,1,3,1 }; return a[q]; }
            if (mission == 8) { const int a[] = { 1,2,1,1,1 }; return a[q]; }
            if (mission == 9) { const int a[] = { 1,1,3,2,1 }; return a[q]; }
            const int a[] = { 1,1,1,1,3 }; return a[q];
        };

    auto getAct2Explanation = [&](int q) -> std::string
        {
            if (mission == 2)
            {
                const std::string a[] = { "BFS visits vertices in layers from the start.", "A queue processes discovered vertices in order.", "DFS follows a path deeply before backtracking.", "DFS explores an unvisited neighbour, then backtracks when needed.", "BFS finds paths with the fewest edges when the graph is unweighted." };
                return a[q];
            }
            if (mission == 3)
            {
                const std::string a[] = { "The source starts at distance 0.", "Vault to Bank costs 4.", "Bank is settled at 4; Airport is next at 7.", "The route through Bank costs 4 + 4 = 8.", "The cheapest route to Safehouse costs 10." };
                return a[q];
            }
            if (mission == 4)
            {
                const std::string a[] = { "A negative edge can improve a previously settled distance.", "4 + (-2) = 2 for Airport.", "Compare distance[u] + weight with distance[v].", "V-1 = 4 passes for five vertices.", "A reachable negative cycle can still reduce a distance." };
                return a[q];
            }
            if (mission == 5)
            {
                const std::string a[] = { "Kruskal selects edges to form a minimum spanning tree.", "It considers edges in increasing weight order.", "An edge joining vertices already connected would create a cycle.", "A tree on V vertices has V-1 edges, so five vertices need four.", "The mission's expected MST weight is 22." };
                return a[q];
            }
            if (mission == 6)
            {
                const std::string a[] = { "Prim grows a minimum spanning tree.", "This mission starts from Vault, vertex 0.", "Choose the cheapest edge from the current tree to an outside vertex.", "Prim must not add an edge that creates a cycle within the tree.", "The mission's expected MST weight is 22." };
                return a[q];
            }
            if (mission == 7)
            {
                const std::string a[] = { "Every directed edge goes from an earlier to a later vertex.", "Kahn's algorithm starts with all indegree-zero vertices.", "Removing incoming edges reduces indegree; zero means ready.", "The valid order must include all five vertices.", "If fewer than all vertices are output, a directed cycle exists." };
                return a[q];
            }
            if (mission == 8)
            {
                const std::string a[] = { "A bipartite graph can be colored with two groups across every edge.", "The two groups are the two colors.", "Each edge must connect opposite colors.", "BFS/DFS can propagate colors through the graph.", "A same-color edge reveals a conflict and proves non-bipartiteness." };
                return a[q];
            }
            if (mission == 9)
            {
                const std::string a[] = { "Removing a bridge increases the number of connected components.", "Removing an articulation point disconnects the graph further.", "Edge 1-3 is a bridge (as is 3-4).", "Vertices 1 and 3 are articulation points.", "Removing a bridge separates part of the network." };
                return a[q];
            }
            const std::string a[] = { "Maximum flow is the greatest feasible amount sent from source to sink.", "The mission defines Vault as source and Escape Point as sink.", "Residual capacity is the additional amount that can be sent.", "Edmonds-Karp uses BFS to find augmenting paths.", "The stated maximum flow is 23, equal to the minimum cut." };
            return a[q];
        };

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

            act2Question = 0;
            act2CorrectAnswers = 0;
            act2QuizStarted = false;
            act2QuestionAnswered = false;
            act2QuizComplete = false;
            act2Feedback = "Press F5 to begin the mission quiz.";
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

            if (inMainMenu && nameEntry && event.type == sf::Event::TextEntered)
            {
                if (event.text.unicode == 8 && !playerName.empty()) playerName.pop_back();
                else if (event.text.unicode >= 32 && event.text.unicode < 127 && playerName.size() < 18) playerName += static_cast<char>(event.text.unicode);
            }

            if (event.type == sf::Event::MouseWheelScrolled && inMainMenu && showInstructions)
            {
                if (event.mouseWheelScroll.delta < 0 && instructionScroll < 6) ++instructionScroll;
                else if (event.mouseWheelScroll.delta > 0 && instructionScroll > 0) --instructionScroll;
            }

            if (event.type == sf::Event::KeyPressed)
            {
                if (inMainMenu)
                {
                    if (showInstructions)
                    {
                        if (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::BackSpace)
                        {
                            showInstructions = false; instructionScroll = 0;
                        }
                        else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::PageDown)
                        {
                            if (instructionScroll < 6) ++instructionScroll;
                        }
                        else if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::PageUp)
                        {
                            if (instructionScroll > 0) --instructionScroll;
                        }
                    }
                    else if (nameEntry)
                    {
                        if (event.key.code == sf::Keyboard::Escape) { nameEntry = false; playerName.clear(); }
                        else if (event.key.code == sf::Keyboard::Enter)
                        {
                            if (playerName.empty()) menuMessage = "Please type your name first.";
                            else { inMainMenu = false; nameEntry = false; mission = 1; resetMission(); }
                        }
                    }
                    else
                    {
                        if (event.key.code == sf::Keyboard::Escape) window.close();
                        else if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) menuSelection = (menuSelection + 3) % 4;
                        else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) menuSelection = (menuSelection + 1) % 4;
                        else if (event.key.code == sf::Keyboard::Enter)
                        {
                            if (menuSelection == 0) { nameEntry = true; playerName.clear(); menuMessage = "Type your name, then press ENTER."; }
                            else if (menuSelection == 1) { showInstructions = true; instructionScroll = 0; }
                            else if (menuSelection == 2) showLeaderboard = true;
                            else window.close();
                        }
                        else if (event.key.code == sf::Keyboard::Tab) showLeaderboard = !showLeaderboard;
                        else if (event.key.code == sf::Keyboard::BackSpace) { showLeaderboard = false; showInstructions = false; }
                    }
                    continue;
                }
                // -----------------------------------------
                // RETURN TO MAIN MENU
                // -----------------------------------------
                if (event.key.code == sf::Keyboard::M)
                {
                    // Save the current session score before returning to the menu.
                    saveLeaderboard();
                    inMainMenu = true;
                    nameEntry = false;
                    showLeaderboard = false;
                    showInstructions = false;
                    menuMessage = "Returned to main menu. Your score is saved.";
                }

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

                if (event.key.code == sf::Keyboard::F5)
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
                    else if (isActQuizMission())
                    {
                        act2Question = 0;
                        act2CorrectAnswers = 0;
                        act2QuizStarted = true;
                        act2QuestionAnswered = false;
                        act2QuizComplete = false;
                        act2Feedback = "Choose an answer with keys 1-4.";
                        algorithmRan = false;
                        status = "Act 2 knowledge check started.";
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
                            sessionCorrect++;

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
                        if (!scoreSavedForMission[mission]) { saveLeaderboard(); scoreSavedForMission[mission] = true; }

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
                // ACT 2 QUIZ: ANSWERS AND NEXT QUESTION
                // -----------------------------------------
                if (isActQuizMission() && act2QuizStarted &&
                    !act2QuestionAnswered && !act2QuizComplete)
                {
                    int selectedOption = 0;
                    if (event.key.code == sf::Keyboard::Num1 || event.key.code == sf::Keyboard::Numpad1) selectedOption = 1;
                    else if (event.key.code == sf::Keyboard::Num2 || event.key.code == sf::Keyboard::Numpad2) selectedOption = 2;
                    else if (event.key.code == sf::Keyboard::Num3 || event.key.code == sf::Keyboard::Numpad3) selectedOption = 3;
                    else if (event.key.code == sf::Keyboard::Num4 || event.key.code == sf::Keyboard::Numpad4) selectedOption = 4;

                    if (selectedOption != 0)
                    {
                        if (selectedOption == getAct2CorrectOption(act2Question))
                        {
                            ++act2CorrectAnswers;
                            ++sessionCorrect;
                            act2Feedback = "CORRECT! " + getAct2Explanation(act2Question);
                        }
                        else
                        {
                            act2Feedback = "NOT QUITE. " + getAct2Explanation(act2Question);
                        }
                        act2QuestionAnswered = true;
                    }
                }

                if (isActQuizMission() && act2QuizStarted &&
                    act2QuestionAnswered && event.key.code == sf::Keyboard::Enter)
                {
                    if (act2Question >= 4)
                    {
                        act2QuizComplete = true;
                        if (!scoreSavedForMission[mission]) { saveLeaderboard(); scoreSavedForMission[mission] = true; }
                        act2Feedback = "Mission knowledge check complete.";
                    }
                    else
                    {
                        ++act2Question;
                        act2QuestionAnswered = false;
                        act2Feedback = "Choose an answer with keys 1-4.";
                    }
                }

                // -----------------------------------------
                // F6: STEP THROUGH ALGORITHM EVENTS
                // Missions 2-10 only.
                // -----------------------------------------

                if (event.key.code == sf::Keyboard::F6 &&
                    mission != 1 &&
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

                if (currentMissionQuizComplete() &&
                    event.key.code == sf::Keyboard::PageDown &&
                    mission < levels.getMissionCount())
                {
                    mission++;
                    resetMission();
                }
                else if (event.key.code == sf::Keyboard::PageDown &&
                    mission < levels.getMissionCount() &&
                    !currentMissionQuizComplete())
                {
                    status = "Complete all five quiz questions before moving to the next mission.";
                }

                if ((mission != 1 || mapQuizComplete) &&
                    event.key.code == sf::Keyboard::PageUp &&
                    mission > 1)
                {
                    mission--;
                    resetMission();
                }

                // -----------------------------------------
                // NUMBER KEYS TO CHANGE MISSION
                // Disabled while Mission 1 quiz is active.
                // -----------------------------------------

                if (!(mission == 1 && mapQuizStarted && !mapQuizComplete) &&
                    !(isActQuizMission() && act2QuizStarted && !act2QuizComplete) &&
                    event.key.code >= sf::Keyboard::Num1 &&
                    event.key.code <= sf::Keyboard::Num9)
                {
                    int n =
                        int(event.key.code) -
                        int(sf::Keyboard::Num1) + 1;

                    if (n <= levels.getMissionCount() &&
                        (n < mission || (n > mission && currentMissionQuizComplete())))
                    {
                        mission = n;
                        resetMission();
                    }
                }

                if (!(mission == 1 && mapQuizStarted && !mapQuizComplete) &&
                    !(isActQuizMission() && act2QuizStarted && !act2QuizComplete) &&
                    event.key.code == sf::Keyboard::Num0 &&
                    levels.getMissionCount() >= 10 &&
                    (10 < mission || (10 > mission && currentMissionQuizComplete())))
                {
                    mission = 10;
                    resetMission();
                }
            }

            // =================================================
            // MOUSE CLICK MOVEMENT
            // =================================================

            if (event.type == sf::Event::MouseButtonPressed &&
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

        // Dedicated menu/name screens: do not render the mission underneath.
        if (inMainMenu)
        {
            window.clear(sf::Color(7, 15, 29));
            if (menuBackgroundLoaded) window.draw(menuBackgroundSprite);
            sf::RectangleShape shade(sf::Vector2f((float)GameHelper::WINDOW_W, (float)GameHelper::WINDOW_H));
            shade.setFillColor(sf::Color(5, 12, 27, 150)); window.draw(shade);
            drawText("FROSTBOUND HEIST", 42, sf::Vector2f(365.f, 70.f), GameHelper::GOLD);
            drawText("THE WINTER ESCAPE NETWORK", 22, sf::Vector2f(390.f, 130.f), GameHelper::CYAN);
            sf::RectangleShape panel(sf::Vector2f(620.f, 430.f));
            panel.setPosition(330.f, 190.f); panel.setFillColor(sf::Color(8, 18, 32, 225));
            panel.setOutlineThickness(2.f); panel.setOutlineColor(sf::Color(180, 205, 225)); window.draw(panel);
            if (nameEntry)
            {
                drawText("PLAYER NAME", 24, sf::Vector2f(515.f, 270.f), GameHelper::CYAN);
                drawText(playerName + "_", 28, sf::Vector2f(490.f, 335.f), sf::Color::White);
                drawText("ENTER: CONTINUE   |   ESC: BACK", 17, sf::Vector2f(430.f, 430.f), GameHelper::GOLD);
                drawText(menuMessage, 16, sf::Vector2f(430.f, 490.f), sf::Color::White);
            }
            else if (showInstructions)
            {
                drawText("MISSION GUIDE", 28, sf::Vector2f(520.f, 210.f), GameHelper::GOLD);
                sf::RectangleShape guidePanel(sf::Vector2f(560.f, 285.f));
                guidePanel.setPosition(360.f, 255.f);
                guidePanel.setFillColor(sf::Color(12, 25, 42, 210));
                guidePanel.setOutlineThickness(1.f);
                guidePanel.setOutlineColor(sf::Color(150, 185, 210));
                window.draw(guidePanel);
                const char* guideLines[] = {
                    "MISSION FLOW: Complete missions in order, 1 to 10.",
                    "Each mission has a city or network challenge to explore.",
                    "Move only between connected districts.",
                    "Blocked routes cannot be used.",
                    "Visit required locations and study the network.",
                    "Press F5 to begin the mission's knowledge quiz.",
                    "Each mission quiz contains five topic questions.",
                    "Choose an answer (1-4) for every question.",
                    "Answers may be right or wrong; all must be answered.",
                    "The next mission stays locked until the quiz is complete.",
                    "After the quiz, finish the mission objectives.",
                    "Correct answers add to your saved leaderboard score.",
                    "Press M during gameplay to return to the main menu."
                };
                const int guideCount = 13;
                const int visibleLines = 7;
                for (int i = 0; i < visibleLines; ++i)
                {
                    int line = instructionScroll + i;
                    if (line < guideCount)
                        drawText(guideLines[line], 15, sf::Vector2f(385.f, 278.f + i * 32.f), sf::Color::White);
                }
                drawText("UP/DOWN or PAGE UP/DOWN: SCROLL", 14, sf::Vector2f(455.f, 555.f), GameHelper::CYAN);
                drawText("BACKSPACE: BACK TO MENU", 15, sf::Vector2f(500.f, 590.f), GameHelper::GOLD);
            }
            else if (showLeaderboard)
            {
                loadLeaderboard();
                drawText("LEADERBOARD", 28, sf::Vector2f(510.f, 220.f), GameHelper::GOLD);
                drawText("RANK", 16, sf::Vector2f(420.f, 280.f), GameHelper::CYAN);
                drawText("PLAYER", 16, sf::Vector2f(545.f, 280.f), GameHelper::CYAN);
                drawText("CORRECT ANSWERS", 16, sf::Vector2f(760.f, 280.f), GameHelper::CYAN);
                for (int i = 0; i < leaderboardCount && i < 8; ++i)
                {
                    float rowY = 320.f + i * 30.f;
                    drawText(std::to_string(i + 1), 16, sf::Vector2f(430.f, rowY), sf::Color::White);
                    drawText(leaderboard[i].name, 16, sf::Vector2f(545.f, rowY), sf::Color::White);
                    drawText(std::to_string(leaderboard[i].score), 16, sf::Vector2f(810.f, rowY), sf::Color::White);
                }
                drawText("BACKSPACE: BACK   |   TAB: MENU", 16, sf::Vector2f(455.f, 580.f), GameHelper::GOLD);
            }
            else
            {
                const char* choices[4] = { "PLAY", "INSTRUCTIONS", "LEADERBOARD", "EXIT" };
                for (int i = 0; i < 4; ++i)
                {
                    sf::RectangleShape item(sf::Vector2f(390.f, 58.f)); item.setPosition(445.f, 245.f + i * 76.f);
                    item.setFillColor(i == menuSelection ? sf::Color(75, 105, 130, 230) : sf::Color(20, 35, 52, 220));
                    item.setOutlineThickness(1.f); item.setOutlineColor(sf::Color(180, 205, 225)); window.draw(item);
                    drawText(choices[i], 22, sf::Vector2f(560.f, 262.f + i * 76.f), i == menuSelection ? GameHelper::GOLD : sf::Color::White);
                }
                drawText("UP / DOWN: SELECT   |   ENTER: OPEN   |   ESC: EXIT", 15, sf::Vector2f(405.f, 565.f), GameHelper::CYAN);
            }
            window.display();
            continue;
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
        // ACT 2: INTERACTIVE QUIZ FOR MISSIONS 3 & 4
        // =================================================
        else if (isActQuizMission())
        {
            drawText("ACT 2 KNOWLEDGE CHECK", 14, sf::Vector2f(978.f, 455.f), sf::Color(255, 105, 122));
            if (!act2QuizStarted)
            {
                drawWrappedText("Press F5 to begin. Answer the algorithm questions using 1-4.", 12, 978.f, 485.f, 36, 18.f, GameHelper::CYAN);
            }
            else if (!act2QuizComplete)
            {
                drawText("QUESTION " + std::to_string(act2Question + 1) + " / 5", 12, sf::Vector2f(978.f, 482.f), GameHelper::CYAN);
                drawWrappedText(getAct2Question(act2Question), 11, 978.f, 505.f, 36, 16.f, sf::Color::White);
                for (int i = 1; i <= 4; ++i)
                {
                    drawWrappedText(std::to_string(i) + ". " + getAct2Option(act2Question, i), 10, 978.f, 552.f + (i - 1) * 27.f, 36, 14.f, sf::Color(215, 225, 233));
                }
                drawWrappedText(act2Feedback, 10, 978.f, 640.f, 36, 14.f, act2QuestionAnswered ? GameHelper::GOLD : GameHelper::CYAN);
                if (act2QuestionAnswered)
                    drawText("ENTER: next question", 10, sf::Vector2f(978.f, 674.f), GameHelper::GOLD);
            }
            else
            {
                drawText("KNOWLEDGE CHECK COMPLETE", 12, sf::Vector2f(978.f, 490.f), GameHelper::GOLD);
                drawText("Correct: " + std::to_string(act2CorrectAnswers) + " / 5", 14, sf::Vector2f(978.f, 520.f), GameHelper::CYAN);
                drawWrappedText(act2Feedback, 10, 978.f, 550.f, 36, 15.f, sf::Color::White);
                drawText("Press R to try again.", 11, sf::Vector2f(978.f, 610.f), GameHelper::GOLD);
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
                "WASD / ARROWS: MOVE   |   F5: START QUIZ   |   1-4: ANSWER   |   ENTER: NEXT   |   R: RESTART   |   M: MAIN MENU   |   ESC: EXIT",
                11,
                sf::Vector2f(20.f, 694.f),
                sf::Color(155, 190, 205)
            );
        }
        else if (isActQuizMission())
        {
            drawText(
                "WASD / ARROWS: MOVE   |   F5: START QUIZ   |   1-4: ANSWER   |   ENTER: NEXT   |   PAGE UP/DOWN: MISSIONS   |   R: RESTART   |   M: MAIN MENU   |   ESC: EXIT",
                10,
                sf::Vector2f(20.f, 694.f),
                sf::Color(155, 190, 205)
            );
        }
        else
        {
            drawText(
                "WASD / ARROWS: MOVE   |   PAGE UP/DOWN: MISSIONS   |   F5: RUN   |   F6: STEP   |   R: RESTART   |   1-0: MISSIONS   |   M: MAIN MENU   |   ESC: EXIT",
                11,
                sf::Vector2f(20.f, 694.f),
                sf::Color(155, 190, 205)
            );
        }


        window.display();
    }

    return 0;
}