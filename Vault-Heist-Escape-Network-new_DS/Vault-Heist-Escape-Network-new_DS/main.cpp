#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cmath>
#include <string>
#include <fstream>
#include "LevelManager.h"
#include "AlgorithmRunner.h"
#include "GameHelper.h"

using namespace sf;
using namespace std;

int main() {
    RenderWindow window(VideoMode(GameHelper::WINDOW_W, GameHelper::WINDOW_H),"VAULT HEIST | ESCAPE NETWORK",Style::Titlebar |Style::Close );

    window.setFramerateLimit(60);
    Music christmasMusic;

    if (christmasMusic.openFromFile( "assets/audio/jingle_bells.ogg"))
    {
        christmasMusic.setLoop(true);
        christmasMusic.setVolume(35.f);
        christmasMusic.play();
    }
    Font font;

    bool fontLoaded = font.loadFromFile(
        "C:/Windows/Fonts/georgiab.ttf"
    );

    if (!fontLoaded)
    {
        fontLoaded = font.loadFromFile("C:/Windows/Fonts/arial.ttf");
    }
    
    Texture menuBackgroundTexture;
    Sprite menuBackgroundSprite;
    bool menuBackgroundLoaded = menuBackgroundTexture.loadFromFile( "assets/winter_menu.png");
    if (menuBackgroundLoaded)
    {
        menuBackgroundSprite.setTexture(menuBackgroundTexture);
        menuBackgroundSprite.setScale(  (float)GameHelper::WINDOW_W / menuBackgroundTexture.getSize().x, (float)GameHelper::WINDOW_H / menuBackgroundTexture.getSize().y );
    }

    Texture backgroundTexture;
    Sprite backgroundSprite;
    bool backgroundLoaded = backgroundTexture.loadFromFile( "assets/winter_bg.png" );

    if (backgroundLoaded)
    {
        backgroundSprite.setTexture(backgroundTexture);
        backgroundSprite.setScale( (float)GameHelper::WINDOW_W / backgroundTexture.getSize().x, (float)GameHelper::WINDOW_H / backgroundTexture.getSize().y );
    }

    Texture walkTexture;
    Texture idleTexture;

    bool walkLoaded = walkTexture.loadFromFile("assets/characters/GraveRobber_walk.png");

    bool idleLoaded = idleTexture.loadFromFile( "assets/characters/GraveRobber_idle.png");

    Sprite character;

    LevelManager levels;

    int mission = 1;

    bool inMainMenu = true;
    bool nameEntry = false;
    int menuSelection = 0; // 0 Play, 1 Instructions, 2 Leaderboard, 3 Exit
    bool showLeaderboard = false;
    bool showInstructions = false;
    int instructionScroll = 0;
    string playerName;
    string menuMessage = "Enter your name, then press ENTER to play.";
    int sessionCorrect = 0;
    bool scoreSavedForMission[11] = {};

    struct LeaderboardEntry { 
        string name; 
        int score;
    };

    const int MAX_LEADERBOARD_ENTRIES = 50;
    LeaderboardEntry leaderboard[MAX_LEADERBOARD_ENTRIES];
    int leaderboardCount = 0;
    auto loadLeaderboard = [&]() {
        leaderboardCount = 0;
        ifstream file("leaderboard.txt");
        string line;
        while (getline(file, line) && leaderboardCount < MAX_LEADERBOARD_ENTRIES) {
            size_t separator = line.find('|');
            if (separator == string::npos) 
                continue;

            LeaderboardEntry entry;
            entry.name = line.substr(0, separator);
            entry.score = 0;

            for (size_t j = separator + 1; j < line.size(); ++j) {
                if (line[j] >= '0' && line[j] <= '9')
                    entry.score = entry.score * 10 + (line[j] - '0');
                else break;
            }

            if (!entry.name.empty()) 
                leaderboard[leaderboardCount++] = entry;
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
        ofstream file("leaderboard.txt", ios::trunc);
        for (int i = 0; i < leaderboardCount; ++i)
            file << leaderboard[i].name << "|" << leaderboard[i].score << "\n";
        };

    loadLeaderboard();

    levels.loadMission(mission);

    const Graph* graph = levels.getCurrentGraph();

    int currentVertex = 0;
    int previousVertex = -1;

    int visited[100];
    int visitedCount = 0;

    Vector2f actorPos;
    Vector2f moveStart;
    Vector2f moveEnd;

    bool travelling = false;

    float moveTime = 0.f;
    float moveDuration = 0.48f;

    float animTime = 0.f;

    int walkFrame = 0;
    int idleFrame = 0;

    bool faceLeft = false;

    string status ="Choose a connected district and leave your trail in the snow.";

    EventRecorder algorithmEvents;
    AlgorithmRunner algorithmRunner;

    int eventStep = -1;

    bool algorithmRan = false;

    string algorithmSummary = "Press F5 to run this mission's algorithm; F6 steps through events.";

    int mapQuestion = 0;
    int mapCorrectAnswers = 0;

    bool mapQuizStarted = false;
    bool mapQuestionAnswered = false;
    bool mapQuizComplete = false;

    string mapFeedback = "Explore the city, then press F5 to begin.";

    int act2Question = 0;
    int act2CorrectAnswers = 0;
    bool act2QuizStarted = false;
    bool act2QuestionAnswered = false;
    bool act2QuizComplete = false;
    string act2Feedback = "Press F5 to begin the mission quiz.";

    auto isActQuizMission = [&]() -> bool {
            return mission == 2 || mission == 3 || mission == 4 ||
                mission == 5 || mission == 6 || mission == 7 ||
                mission == 8 || mission == 9 || mission == 10;
        };

    auto currentMissionQuizComplete = [&]() -> bool
        {
            if (mission == 1)
                return mapQuizComplete;

            return act2QuizComplete;
        };

    auto getAct2Question = [&](int q) -> string
        {
            if (mission == 2)
            {
                const string a[] = {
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
                const string a[] = {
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
                const string a[] = {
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
                const string a[] = {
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
                const string a[] = {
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
                const string a[] = {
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
                const string a[] = {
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
                const string a[] = {
                    "What is a bridge in an undirected graph?",
                    "What is an articulation point?",
                    "Which edge is a bridge in this mission?",
                    "Which vertices are articulation points?",
                    "What happens if a bridge is removed?"
                };
                return a[q];
            }
            const string a[] = {
                "What does maximum flow calculate?",
                "Which vertices are source and sink?",
                "What is a residual capacity?",
                "What does Edmonds-Karp use to find augmenting paths?",
                "What is the maximum flow for this mission?"
            };
            return a[q];
        };

    auto getAct2Option = [&](int q, int option) -> string
        {
            if (mission == 2)
            {
                const string a[5][4] = {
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
                const string a[5][4] = {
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
                const string a[5][4] = {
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
                const string a[5][4] = {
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
                const string a[5][4] = {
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
                const string a[5][4] = {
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
                const string a[5][4] = {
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
                const string a[5][4] = {
                    {"An edge whose removal increases components", "A vertex with no neighbours", "The heaviest edge", "Any cycle edge"},
                    {"A vertex whose removal increases components", "A vertex with degree 1", "The source vertex", "Any visited vertex"},
                    {"0-1", "0-2", "1-3", "1-2"},
                    {"0 and 2", "1 and 3", "2 and 4", "0 and 4"},
                    {"The graph becomes disconnected into more components", "Nothing changes", "All weights become zero", "A cycle is created"}
                };
                return a[q][option - 1];
            }
            const string a[5][4] = {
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

    auto getAct2Explanation = [&](int q) -> string
        {
            if (mission == 2)
            {
                const string a[] = { "BFS visits vertices in layers from the start.", "A queue processes discovered vertices in order.", "DFS follows a path deeply before backtracking.", "DFS explores an unvisited neighbour, then backtracks when needed.", "BFS finds paths with the fewest edges when the graph is unweighted." };
                return a[q];
            }
            if (mission == 3)
            {
                const string a[] = { "The source starts at distance 0.", "Vault to Bank costs 4.", "Bank is settled at 4; Airport is next at 7.", "The route through Bank costs 4 + 4 = 8.", "The cheapest route to Safehouse costs 10." };
                return a[q];
            }
            if (mission == 4)
            {
                const string a[] = { "A negative edge can improve a previously settled distance.", "4 + (-2) = 2 for Airport.", "Compare distance[u] + weight with distance[v].", "V-1 = 4 passes for five vertices.", "A reachable negative cycle can still reduce a distance." };
                return a[q];
            }
            if (mission == 5)
            {
                const string a[] = { "Kruskal selects edges to form a minimum spanning tree.", "It considers edges in increasing weight order.", "An edge joining vertices already connected would create a cycle.", "A tree on V vertices has V-1 edges, so five vertices need four.", "The mission's expected MST weight is 22." };
                return a[q];
            }
            if (mission == 6)
            {
                const string a[] = { "Prim grows a minimum spanning tree.", "This mission starts from Vault, vertex 0.", "Choose the cheapest edge from the current tree to an outside vertex.", "Prim must not add an edge that creates a cycle within the tree.", "The mission's expected MST weight is 22." };
                return a[q];
            }
            if (mission == 7)
            {
                const string a[] = { "Every directed edge goes from an earlier to a later vertex.", "Kahn's algorithm starts with all indegree-zero vertices.", "Removing incoming edges reduces indegree; zero means ready.", "The valid order must include all five vertices.", "If fewer than all vertices are output, a directed cycle exists." };
                return a[q];
            }
            if (mission == 8)
            {
                const string a[] = { "A bipartite graph can be colored with two groups across every edge.", "The two groups are the two colors.", "Each edge must connect opposite colors.", "BFS/DFS can propagate colors through the graph.", "A same-color edge reveals a conflict and proves non-bipartiteness." };
                return a[q];
            }
            if (mission == 9)
            {
                const string a[] = { "Removing a bridge increases the number of connected components.", "Removing an articulation point disconnects the graph further.", "Edge 1-3 is a bridge (as is 3-4).", "Vertices 1 and 3 are articulation points.", "Removing a bridge separates part of the network." };
                return a[q];
            }
            const string a[] = { "Maximum flow is the greatest feasible amount sent from source to sink.", "The mission defines Vault as source and Escape Point as sink.", "Residual capacity is the additional amount that can be sent.", "Edmonds-Karp uses BFS to find augmenting paths.", "The stated maximum flow is 23, equal to the minimum cut." };
            return a[q];
        };

    auto getMapQuestion = [&](int q) -> string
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

    auto getMapOption = [&](int q, int option) -> string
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

    auto getMapExplanation = [&](int q) -> string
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

    auto screenPos = [&](const ::Vertex* v) -> Vector2f
        {
            if (!v || !graph || graph->getVertexCount() == 0)
                return Vector2f(GameHelper::GRAPH_LEFT, GameHelper::GRAPH_TOP);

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

            status = "Fresh snowfall. Find the connected route out of the Vault.";

            algorithmEvents.clear();

            eventStep = -1;
            algorithmRan = false;

            algorithmSummary = "Press F5 to run this mission's algorithm; F6 steps through events.";

            // Reset Mission 1 quiz.
            mapQuestion = 0;
            mapCorrectAnswers = 0;

            mapQuizStarted = false;
            mapQuestionAnswered = false;
            mapQuizComplete = false;

            mapFeedback = "Explore the city, then press F5 to begin.";

            act2Question = 0;
            act2CorrectAnswers = 0;
            act2QuizStarted = false;
            act2QuestionAnswered = false;
            act2QuizComplete = false;
            act2Feedback = "Press F5 to begin the mission quiz.";
        };

    auto drawText = [&](  const string& s, unsigned size, Vector2f p, Color c = Color::White )
        {
            if (!fontLoaded)
                return;

            Text t(s, font, size);

            t.setStyle(Text::Bold);
            t.setOutlineThickness(0.7f);
            t.setOutlineColor(Color(4, 14, 27, 220));

            t.setPosition(p);
            t.setFillColor(c);

            window.draw(t);
        };

    auto drawWrappedText = [&](const string& content, unsigned size, float x,float y, int maxCharacters, float lineGap, Color color)
        {
            string line;
            string word;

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
                            drawText(line, size, Vector2f(x, y), color);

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
                            drawText(line, size, Vector2f(x, y), color);
                            line.clear();
                        }

                        y += lineGap;
                    }
                }
            }

            if (!line.empty())
                drawText(line, size, Vector2f(x, y), color);
        };

    auto wasVisited = [&](int id) -> bool
        {
            for (int i = 0; i < visitedCount; i++)
            {
                if (visited[i] == id)
                    return true;
            }

            return false;
        };

    auto moveToVertex = [&](int targetID)
        {
            if (travelling)
                return;

            const ::Vertex* target = getVertex(targetID);

            if (!target || targetID == currentVertex)
                return;

            if (!GameHelper::edgeAllows(graph, currentVertex, targetID))
            {
                status = "No permitted street connects in that direction.";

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

            status = "Traversing edge: " + to_string(previousVertex) + " -> " + to_string(currentVertex) + ".";
        };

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

    resetMission();

    Clock clock;

    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();

        if (dt > 0.04f)
            dt = 0.04f;

        Event event;

        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed)
                window.close();

            if (inMainMenu && nameEntry && event.type == Event::TextEntered)
            {
                if (event.text.unicode == 8 && !playerName.empty()) playerName.pop_back();
                else if (event.text.unicode >= 32 && event.text.unicode < 127 && playerName.size() < 18) playerName += static_cast<char>(event.text.unicode);
            }

            if (event.type == Event::MouseWheelScrolled && inMainMenu && showInstructions)
            {
                if (event.mouseWheelScroll.delta < 0 && instructionScroll < 6) ++instructionScroll;
                else if (event.mouseWheelScroll.delta > 0 && instructionScroll > 0) --instructionScroll;
            }

            if (event.type == Event::KeyPressed)
            {
                if (inMainMenu)
                {
                    if (showInstructions)
                    {
                        if (event.key.code == Keyboard::Escape || event.key.code == Keyboard::BackSpace)
                        {
                            showInstructions = false; instructionScroll = 0;
                        }
                        else if (event.key.code == Keyboard::Down || event.key.code == Keyboard::PageDown)
                        {
                            if (instructionScroll < 6) ++instructionScroll;
                        }
                        else if (event.key.code == Keyboard::Up || event.key.code == Keyboard::PageUp)
                        {
                            if (instructionScroll > 0) --instructionScroll;
                        }
                    }
                    else if (nameEntry)
                    {
                        if (event.key.code == Keyboard::Escape) { nameEntry = false; playerName.clear(); }
                        else if (event.key.code == Keyboard::Enter)
                        {
                            if (playerName.empty()) menuMessage = "Please type your name first.";
                            else { inMainMenu = false; nameEntry = false; mission = 1; resetMission(); }
                        }
                    }
                    else
                    {
                        if (event.key.code == Keyboard::Escape) window.close();
                        else if (event.key.code == Keyboard::Up || event.key.code == Keyboard::W) menuSelection = (menuSelection + 3) % 4;
                        else if (event.key.code == Keyboard::Down || event.key.code == Keyboard::S) menuSelection = (menuSelection + 1) % 4;
                        else if (event.key.code == Keyboard::Enter)
                        {
                            if (menuSelection == 0) { nameEntry = true; playerName.clear(); menuMessage = "Type your name, then press ENTER."; }
                            else if (menuSelection == 1) { showInstructions = true; instructionScroll = 0; }
                            else if (menuSelection == 2) showLeaderboard = true;
                            else window.close();
                        }
                        else if (event.key.code == Keyboard::Tab) showLeaderboard = !showLeaderboard;
                        else if (event.key.code == Keyboard::BackSpace) { showLeaderboard = false; showInstructions = false; }
                    }
                    continue;
                }
                if (event.key.code == Keyboard::M)
                {
                    // Save the current session score before returning to the menu.
                    saveLeaderboard();
                    inMainMenu = true;
                    nameEntry = false;
                    showLeaderboard = false;
                    showInstructions = false;
                    menuMessage = "Returned to main menu. Your score is saved.";
                }

                if (event.key.code == Keyboard::Escape)
                    window.close();

                if (event.key.code == Keyboard::R)
                    resetMission();

                if (event.key.code == Keyboard::F5)
                {
                    if (mission == 1)
                    {
                        mapQuestion = 0;
                        mapCorrectAnswers = 0;

                        mapQuizStarted = true;
                        mapQuestionAnswered = false;
                        mapQuizComplete = false;

                        mapFeedback = "Select your answer using keys 1-4.";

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

                if (mission == 1 &&  mapQuizStarted && !mapQuestionAnswered && !mapQuizComplete)
                {
                    int selectedOption = 0;

                    if (event.key.code == Keyboard::Num1)
                        selectedOption = 1;

                    else if (event.key.code == Keyboard::Num2)
                        selectedOption = 2;

                    else if (event.key.code == Keyboard::Num3)
                        selectedOption = 3;

                    else if (event.key.code == Keyboard::Num4)
                        selectedOption = 4;

                    if (selectedOption != 0)
                    {
                        if (selectedOption == getMapCorrectOption(mapQuestion))
                        {
                            mapCorrectAnswers++;
                            sessionCorrect++;

                            mapFeedback = "CORRECT! " + getMapExplanation(mapQuestion);
                        }
                        else
                        {
                            mapFeedback =  "INCORRECT! " + getMapExplanation(mapQuestion);
                        }

                        mapQuestionAnswered = true;
                    }
                }

                if (mission == 1 && mapQuizStarted && mapQuestionAnswered && event.key.code == Keyboard::Enter)
                {
                    if (mapQuestion == 4)
                    {
                        mapQuizComplete = true;
                        if (!scoreSavedForMission[mission]) { saveLeaderboard(); scoreSavedForMission[mission] = true; }

                        mapFeedback = "Knowledge Check completed!";
                    }
                    else
                    {
                        mapQuestion++;

                        mapQuestionAnswered = false;

                        mapFeedback =  "Select your answer using keys 1-4.";
                    }
                }

                if (isActQuizMission() && act2QuizStarted && !act2QuestionAnswered && !act2QuizComplete)
                {
                    int selectedOption = 0;
                    if (event.key.code == Keyboard::Num1 || event.key.code == Keyboard::Numpad1) selectedOption = 1;
                    else if (event.key.code == Keyboard::Num2 || event.key.code == Keyboard::Numpad2) selectedOption = 2;
                    else if (event.key.code == Keyboard::Num3 || event.key.code == Keyboard::Numpad3) selectedOption = 3;
                    else if (event.key.code == Keyboard::Num4 || event.key.code == Keyboard::Numpad4) selectedOption = 4;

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

                if (isActQuizMission() && act2QuizStarted &&  act2QuestionAnswered && event.key.code == Keyboard::Enter)
                {
                    if (act2Question >= 4)
                    {
                        act2QuizComplete = true;
                        if (!scoreSavedForMission[mission]) {
                            saveLeaderboard();
                            scoreSavedForMission[mission] = true;
                        }

                        act2Feedback = "Mission knowledge check complete.";
                    }
                    else
                    {
                        ++act2Question;
                        act2QuestionAnswered = false;
                        act2Feedback = "Choose an answer with keys 1-4.";
                    }
                }

                if (event.key.code == Keyboard::F6 && mission != 1 && algorithmEvents.getEventCount() > 0)
                {
                    if (eventStep + 1 < algorithmEvents.getEventCount())
                    {
                        eventStep++;
                    }

                    const AlgorithmEvent* e = algorithmEvents.getEventAt(eventStep);

                    if (e)
                    {
                        status = "Step " +  to_string(eventStep + 1) +  "/" + to_string( algorithmEvents.getEventCount() ) +  ": " + e->message;
                    }
                }

                if (event.key.code == Keyboard::Up ||event.key.code == Keyboard::W)
                {
                    moveInDirection(0, -1);
                }

                if (event.key.code == Keyboard::Down ||  event.key.code == Keyboard::S)
                {
                    moveInDirection(0, 1);
                }

                if (event.key.code == Keyboard::Left || event.key.code == Keyboard::A)
                {
                    moveInDirection(-1, 0);
                }

                if (event.key.code == Keyboard::Right || event.key.code == Keyboard::D)
                {
                    moveInDirection(1, 0);
                }

                if (currentMissionQuizComplete() && event.key.code == Keyboard::PageDown && mission < levels.getMissionCount())
                {
                    mission++;
                    resetMission();
                }
                else if (event.key.code == Keyboard::PageDown &&  mission < levels.getMissionCount() &&!currentMissionQuizComplete())
                {
                    status = "Complete all five quiz questions before moving to the next mission.";
                }

                if ((mission != 1 || mapQuizComplete) && event.key.code == Keyboard::PageUp &&  mission > 1)
                {
                    mission--;
                    resetMission();
                }

                if (event.key.code >= Keyboard::Num1 && event.key.code <= Keyboard::Num9)
                {
                    int n = int(event.key.code) - int(Keyboard::Num1) + 1;

                    if (n <= levels.getMissionCount() && (n < mission || (n > mission && currentMissionQuizComplete())))
                    {
                        mission = n;
                        resetMission();
                    }
                }

                if (event.key.code == Keyboard::Num0 &&  levels.getMissionCount() >= 10 && (10 < mission || (10 > mission && currentMissionQuizComplete())))
                {
                    mission = 10;
                    resetMission();
                }
            }

            if (event.type == Event::MouseButtonPressed && event.mouseButton.button == Mouse::Left && !travelling)
            {
                Vector2f mouse( (float)event.mouseButton.x,  (float)event.mouseButton.y );

                for (int i = 0; graph && i < graph->getVertexCount(); i++)
                {
                    const ::Vertex* v = graph->getVertexAt(i);

                    if (!v)
                        continue;

                    Vector2f p = screenPos(v);

                    if (GameHelper::distance(mouse, p) <= GameHelper::NODE_RADIUS + 8.f)
                    {
                        if (v->id == currentVertex)
                        {
                            status =
                                "You are already at this district.";

                            break;
                        }

                        if (!GameHelper::edgeAllows(graph, currentVertex, v->id ))
                        {
                            status = "No permitted street connects these districts. Follow the graph edges.";

                            break;
                        }

                        moveToVertex(v->id);

                        break;
                    }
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

            actorPos = moveStart + (moveEnd - moveStart) * t;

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

                status =  "Arrived at district " +  to_string(currentVertex) + ". Choose the next legal edge.";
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

        if (inMainMenu)
        {
            window.clear(Color(7, 15, 29));
            if (menuBackgroundLoaded) window.draw(menuBackgroundSprite);
            RectangleShape shade(Vector2f((float)GameHelper::WINDOW_W, (float)GameHelper::WINDOW_H));
            shade.setFillColor(Color(5, 12, 27, 150)); window.draw(shade);
            drawText("FROSTBOUND HEIST", 42, Vector2f(365.f, 70.f), GameHelper::GOLD);
            drawText("THE WINTER ESCAPE NETWORK", 22, Vector2f(390.f, 130.f), GameHelper::CYAN);
            RectangleShape panel(Vector2f(620.f, 430.f));
            panel.setPosition(330.f, 190.f); panel.setFillColor(Color(8, 18, 32, 225));
            panel.setOutlineThickness(2.f); panel.setOutlineColor(Color(180, 205, 225)); window.draw(panel);

            if (nameEntry)
            {
                drawText("PLAYER NAME", 24, Vector2f(515.f, 270.f), GameHelper::CYAN);
                drawText(playerName + "_", 28, Vector2f(490.f, 335.f), Color::White);
                drawText("ENTER: CONTINUE   |   ESC: BACK", 17, Vector2f(430.f, 430.f), GameHelper::GOLD);
                drawText(menuMessage, 16, Vector2f(430.f, 490.f), Color::White);
            }
            else if (showInstructions)
            {
                drawText("MISSION GUIDE", 28, Vector2f(520.f, 210.f), GameHelper::GOLD);
                RectangleShape guidePanel(Vector2f(560.f, 285.f));
                guidePanel.setPosition(360.f, 255.f);
                guidePanel.setFillColor(Color(12, 25, 42, 210));
                guidePanel.setOutlineThickness(1.f);
                guidePanel.setOutlineColor(Color(150, 185, 210));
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
                        drawText(guideLines[line], 15, Vector2f(385.f, 278.f + i * 32.f), Color::White);
                }
                drawText("UP/DOWN or PAGE UP/DOWN: SCROLL", 14, Vector2f(455.f, 555.f), GameHelper::CYAN);
                drawText("BACKSPACE: BACK TO MENU", 15, Vector2f(500.f, 590.f), GameHelper::GOLD);
            }
            else if (showLeaderboard)
            {
                loadLeaderboard();
                drawText("LEADERBOARD", 28, Vector2f(510.f, 220.f), GameHelper::GOLD);
                drawText("RANK", 16, Vector2f(420.f, 280.f), GameHelper::CYAN);
                drawText("PLAYER", 16, Vector2f(545.f, 280.f), GameHelper::CYAN);
                drawText("CORRECT ANSWERS", 16, Vector2f(760.f, 280.f), GameHelper::CYAN);
                for (int i = 0; i < leaderboardCount && i < 8; ++i)
                {
                    float rowY = 320.f + i * 30.f;
                    drawText(to_string(i + 1), 16, Vector2f(430.f, rowY), Color::White);
                    drawText(leaderboard[i].name, 16, Vector2f(545.f, rowY), Color::White);
                    drawText(to_string(leaderboard[i].score), 16, Vector2f(810.f, rowY), Color::White);
                }
                drawText("BACKSPACE: BACK   |   TAB: MENU", 16, Vector2f(455.f, 580.f), GameHelper::GOLD);
            }
            else
            {
                const char* choices[4] = { "PLAY", "INSTRUCTIONS", "LEADERBOARD", "EXIT" };
                for (int i = 0; i < 4; ++i)
                {
                    RectangleShape item(Vector2f(390.f, 58.f)); item.setPosition(445.f, 245.f + i * 76.f);
                    item.setFillColor(i == menuSelection ? Color(75, 105, 130, 230) : Color(20, 35, 52, 220));
                    item.setOutlineThickness(1.f); item.setOutlineColor(Color(180, 205, 225)); window.draw(item);
                    drawText(choices[i], 22, Vector2f(560.f, 262.f + i * 76.f), i == menuSelection ? GameHelper::GOLD : Color::White);
                }
                drawText("UP / DOWN: SELECT   |   ENTER: OPEN   |   ESC: EXIT", 15, Vector2f(405.f, 565.f), GameHelper::CYAN);
            }
            window.display();
            continue;
        }

        window.clear(GameHelper::INK);

        if (backgroundLoaded)
        {
            window.draw(backgroundSprite);
        }
        else
        {
            window.clear(Color(8, 13, 25));

            CircleShape moon(78.f);

            moon.setPosition(760.f, 150.f);
            moon.setFillColor(Color(35, 55, 83, 100));

            window.draw(moon);

            // Distant skyline.
            for (int i = 0; i < 18; i++)
            {
                float w = 42.f + (i % 4) * 17.f;
                float h = 150.f + (i % 6) * 42.f;

                RectangleShape building( Vector2f(w, h) );

                building.setPosition( i * 56.f,  684.f - h  );

                building.setFillColor( Color(  12 + (i % 3) * 3, 22 + (i % 4) * 3, 39 + (i % 3) * 5  ) );

                window.draw(building);

                for (int j = 0; j < 4; j++)
                {
                    RectangleShape light(  Vector2f(4.f, 8.f) );

                    light.setPosition( i * 56.f + 9.f + (j % 2) * 13.f,  684.f - h + 18.f + j * 24.f );

                    light.setFillColor( Color(52, 190, 205, 105) );

                    window.draw(light);
                }
            }

            RectangleShape road(  Vector2f(950.f, 78.f) );

            road.setPosition(0.f, 606.f);
            road.setFillColor(Color(8, 12, 20, 230));

            window.draw(road);

            for (int i = 0; i < 16; i++)
            {
                RectangleShape dash(  Vector2f(28.f, 3.f) );

                dash.setPosition(i * 62.f, 644.f);

                dash.setFillColor(
                    Color(70, 190, 205, 110)
                );

                window.draw(dash);
            }
        }

        RectangleShape graphStage(  Vector2f(950.f, GameHelper::WINDOW_H - 148.f) );

        graphStage.setPosition(0.f, 112.f);
        graphStage.setFillColor(Color(5, 18, 35, 205));
        graphStage.setOutlineThickness(2.f);
        graphStage.setOutlineColor( Color(210, 235, 255, 120) );

        window.draw(graphStage);

        RectangleShape graphRail( Vector2f(5.f, GameHelper::WINDOW_H - 148.f) );

        graphRail.setPosition(944.f, 112.f);
        graphRail.setFillColor(Color(190, 42, 62, 235));

        window.draw(graphRail);

        RectangleShape header(  Vector2f((float)GameHelper::WINDOW_W, 112.f) );

        header.setFillColor(  Color(7, 12, 20, 242) );

        window.draw(header);

        RectangleShape sidebar(  Vector2f(330.f, GameHelper::WINDOW_H - 112.f) );

        sidebar.setPosition(950.f, 112.f);
        sidebar.setFillColor(Color(7, 20, 38, 246));
        sidebar.setOutlineThickness(2.f);
        sidebar.setOutlineColor(  Color(235, 241, 255, 220) );

        window.draw(sidebar);

        RectangleShape sidebarTop( Vector2f(330.f, 8.f) );

        sidebarTop.setPosition(950.f, 112.f);
        sidebarTop.setFillColor(Color(190, 42, 62));

        window.draw(sidebarTop);

        for (int i = 0; i < 5; i++)
        {
            CircleShape flake(2.2f);

            flake.setPosition(  1235.f + i * 9.f, 139.f + (i % 2) * 5.f );

            flake.setFillColor( sf::Color(230, 247, 255, 230) );

            window.draw(flake);
        }

        sf::Vertex flakeLines[] ={
            sf::Vertex(  sf::Vector2f(1247.f, 164.f), Color(225, 245, 255)  ),

            sf::Vertex( sf::Vector2f(1261.f, 164.f), Color(225, 245, 255) ),

            sf::Vertex(  sf::Vector2f(1254.f, 157.f),  Color(225, 245, 255) ),

            sf::Vertex(  sf::Vector2f(1254.f, 171.f),  Color(225, 245, 255) ),

            sf::Vertex(  sf::Vector2f(1249.f, 159.f), Color(225, 245, 255) ),
            sf::Vertex( sf::Vector2f(1259.f, 169.f),   Color(225, 245, 255)  ),
            sf::Vertex(   sf::Vector2f(1249.f, 169.f), Color(225, 245, 255)  ),
            sf::Vertex(  sf::Vector2f(1259.f, 159.f),   Color(225, 245, 255) )
        };

        window.draw(flakeLines, 8,Lines);

        CircleShape holly(5.f);

        holly.setPosition(1218.f, 157.f);
        holly.setFillColor(Color(190, 42, 62));

        window.draw(holly);

        const MissionInfo* info = levels.getMissionInfo(mission);

        drawText( "FROSTBOUND HEIST  /  THE WINTER ESCAPE NETWORK",   27,   Vector2f(28.f, 12.f),   GameHelper::GOLD);

        RectangleShape headerRule(  Vector2f(500.f, 2.f));

        headerRule.setPosition(30.f, 106.f);
        headerRule.setFillColor(  Color(151, 219, 242, 170) );

        window.draw(headerRule);

        drawText(  "WINTER ACT " + to_string(info ? info->actNumber : 1) +  "   MISSION " +  to_string(mission) +  " / 10", 16, Vector2f(30.f, 52.f), GameHelper::CYAN );

        drawText(
            info ? info->title : "Graph Mission",
            24,
            Vector2f(30.f, 73.f)
        );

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

            Vector2f p = screenPos(a);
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
                    ? Color(255, 218, 145)
                    : Color(185, 235, 255)
                ),

                sf::Vertex(
                    q,
                    used
                    ? Color(255, 218, 145)
                    : Color(185, 235, 255)
                )
            };

            window.draw(line, 2, Lines);

            sf::Vector2f mid = (p + q) * 0.5f;

            CircleShape labelBG(13.f);

            labelBG.setOrigin(13.f, 13.f);
            labelBG.setPosition(mid);
            labelBG.setFillColor(
                Color(5, 19, 35, 245)
            );

            labelBG.setOutlineThickness(1.f);

            labelBG.setOutlineColor(
                used
                ? Color(255, 218, 145)
                : Color(190, 42, 62)
            );

            window.draw(labelBG);

            string label =
                mission == 10
                ? "c" + to_string(e->capacity)
                : "w" + to_string(e->weight);

            drawText(
                label,
                12,
                sf::Vector2f(mid.x - 12.f, mid.y - 8.f),
                used ? GameHelper::GOLD : Color(210, 222, 231)
            );

            // Directed edge arrow.
            if (e->directed)
            {
                sf::Vector2f d = q - p;

                float len = sqrt(
                    d.x * d.x + d.y * d.y
                );

                if (len > 1.f)
                {
                    d /= len;

                    sf::Vector2f tip =
                        q - d * (GameHelper::NODE_RADIUS + 4.f);

                    sf::Vector2f perp(-d.y, d.x);

                    ConvexShape arrow;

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
                        : Color(230, 245, 255)
                    );

                    window.draw(arrow);
                }
            }
        }


        for (int i = 0;
            graph && i < graph->getVertexCount();
            i++)
        {
            const ::Vertex* v = graph->getVertexAt(i);

            if (!v)
                continue;

            Vector2f p = screenPos(v);

            CircleShape node(GameHelper::NODE_RADIUS);

            node.setOrigin(
                GameHelper::NODE_RADIUS,
                GameHelper::NODE_RADIUS
            );

            node.setPosition(p);

            node.setFillColor(
                v->id == currentVertex
                ? Color(198, 38, 57)
                : (wasVisited(v->id)
                    ? Color(127, 35, 54)
                    : Color(45, 32, 49))
            );

            node.setOutlineThickness(
                v->id == currentVertex ? 5.f : 3.f
            );

            node.setOutlineColor(
                v->id == currentVertex
                ? Color(255, 245, 218)
                : (wasVisited(v->id)
                    ? Color(255, 205, 153)
                    : Color(194, 235, 255))
            );

            window.draw(node);

            // Snow cap.
            CircleShape snowCap(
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
                Color(235, 247, 255, 245)
            );

            window.draw(snowCap);

            CircleShape snowSpark(2.4f);

            snowSpark.setPosition(
                p.x - 13.f,
                p.y - 18.f
            );

            snowSpark.setFillColor(
                Color(255, 255, 255, 235)
            );

            window.draw(snowSpark);

            float nameOffset = GameHelper::maxFloat(
                20.f,
                (float)v->name.size() * 4.f
            );

            drawText(
                v->name,
                14,
                Vector2f(
                    p.x - nameOffset,
                    p.y + GameHelper::NODE_RADIUS + 7.f
                ),
                wasVisited(v->id)
                ? GameHelper::CYAN
                : Color(225, 233, 240)
            );

            drawText(
                to_string(v->id),
                13,
                Vector2f(p.x - 5.f, p.y - 9.f),
                Color::White
            );
        }


        if (walkLoaded || idleLoaded)
        {
            if (travelling && walkLoaded)
            {
                character.setTexture(
                    walkTexture,
                    true
                );

                character.setTextureRect(
                    IntRect(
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
                    IntRect(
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
            CircleShape fallback(12.f);

            fallback.setOrigin(12.f, 12.f);
            fallback.setPosition(actorPos);
            fallback.setFillColor(GameHelper::GOLD);

            window.draw(fallback);
        }

        drawText(
            "WINTER MISSION BRIEF",
            20,
            Vector2f(978.f, 139.f),
            Color(255, 224, 180)
        );

        drawText(
            info ? info->algorithmName : "Graph Algorithm",
            16,
            Vector2f(978.f, 174.f),
            GameHelper::CYAN
        );

        drawText(
            "YOUR WINTER OBJECTIVE",
            14,
            Vector2f(978.f, 220.f),
            Color(255, 105, 122)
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
                Color::White
            );
        }

    

        drawText(
            "ESCAPE ROUTE STATUS",
            14,
            Vector2f(978.f, 370.f),
            Color(255, 105, 122)
        );

        drawText(
            "Current node: " +
            to_string(currentVertex),
            15,
            Vector2f(978.f, 397.f),
            GameHelper::CYAN
        );

        drawText(
            "Visited: " +
            to_string(visitedCount) +
            " / " +
            to_string(
                graph ? graph->getVertexCount() : 0
            ),
            15,
            Vector2f(978.f, 423.f),
            GameHelper::CYAN
        );


        if (mission == 1)
        {
            drawText(
                "CITY KNOWLEDGE CHECK",
                15,
                Vector2f(978.f, 455.f),
                GameHelper::GOLD
            );

            if (!mapQuizStarted)
            {
                drawText(
                    "Explore the city first.",
                    13,
                    Vector2f(978.f, 490.f),
                    GameHelper::CYAN
                );

                drawText(
                    "Press F5 to begin.",
                    13,
                    Vector2f(978.f, 520.f)
                );
            }
            else if (!mapQuizComplete)
            {
                drawText(
                    "QUESTION " +
                    to_string(mapQuestion + 1) +
                    " / 5",
                    13,
                    Vector2f(978.f, 485.f),
                    GameHelper::CYAN
                );

                drawWrappedText(
                    getMapQuestion(mapQuestion),
                    12,
                    978.f,
                    510.f,
                    37,
                    19.f,
                    Color::White
                );

                for (int i = 1; i <= 4; i++)
                {
                    drawText(
                        to_string(i) +
                        ". " +
                        getMapOption(mapQuestion, i),
                        12,
                        Vector2f(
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
                        Vector2f(978.f, 672.f),
                        GameHelper::GOLD
                    );
                }
            }
            else
            {
                drawText(
                    "KNOWLEDGE CHECK COMPLETE",
                    13,
                    Vector2f(978.f, 490.f),
                    GameHelper::GOLD
                );

                drawText(
                    "Correct answers: " +
                    to_string(mapCorrectAnswers) +
                    " / 5",
                    15,
                    Vector2f(978.f, 525.f),
                    GameHelper::CYAN
                );

                drawText(
                    "Press R to try again.",
                    12,
                    Vector2f(978.f, 560.f)
                );
            }
        }

        else if (isActQuizMission())
        {
            drawText("ACT 2 KNOWLEDGE CHECK", 14, Vector2f(978.f, 455.f), Color(255, 105, 122));
            if (!act2QuizStarted)
            {
                drawWrappedText("Press F5 to begin. Answer the algorithm questions using 1-4.", 12, 978.f, 485.f, 36, 18.f, GameHelper::CYAN);
            }
            else if (!act2QuizComplete)
            {
                drawText("QUESTION " + to_string(act2Question + 1) + " / 5", 12, Vector2f(978.f, 482.f), GameHelper::CYAN);
                drawWrappedText(getAct2Question(act2Question), 11, 978.f, 505.f, 36, 16.f, Color::White);
                for (int i = 1; i <= 4; ++i)
                {
                    drawWrappedText(to_string(i) + ". " + getAct2Option(act2Question, i), 10, 978.f, 552.f + (i - 1) * 27.f, 36, 14.f, Color(215, 225, 233));
                }
                drawWrappedText(act2Feedback, 10, 978.f, 640.f, 36, 14.f, act2QuestionAnswered ? GameHelper::GOLD : GameHelper::CYAN);
                if (act2QuestionAnswered)
                    drawText("ENTER: next question", 10, Vector2f(978.f, 674.f), GameHelper::GOLD);
            }
            else
            {
                drawText("KNOWLEDGE CHECK COMPLETE", 12, Vector2f(978.f, 490.f), GameHelper::GOLD);
                drawText("Correct: " + to_string(act2CorrectAnswers) + " / 5", 14, Vector2f(978.f, 520.f), GameHelper::CYAN);
                drawWrappedText(act2Feedback, 10, 978.f, 550.f, 36, 15.f, Color::White);
                drawText("Press R to try again.", 11, Vector2f(978.f, 610.f), GameHelper::GOLD);
            }
        }

        else
        {
            drawText(
                "ALGORITHM EXECUTION",
                14,
                Vector2f(978.f, 455.f),
                Color(255, 105, 122)
            );

            drawWrappedText(
                algorithmSummary,
                12,
                978.f,
                477.f,
                37,
                18.f,
                Color(215, 225, 233)
            );

            if (eventStep >= 0)
            {
                const AlgorithmEvent* e =
                    algorithmEvents.getEventAt(eventStep);

                if (e)
                {
                    drawText(
                        "Event " +
                        to_string(eventStep + 1) +
                        "/" +
                        to_string(
                            algorithmEvents.getEventCount()
                        ),
                        12,
                        Vector2f(978.f, 515.f),
                        GameHelper::CYAN
                    );

                    drawWrappedText(
                        e->message,
                        11,
                        978.f,
                        535.f,
                        38,
                        16.f,
                        Color(215, 225, 233)
                    );
                }
            }

            drawText(
                "FIELD REPORT",
                14,
                Vector2f(978.f, 585.f),
                Color(255, 105, 122)
            );

            drawWrappedText(
                status,
                12,
                978.f,
                608.f,
                37,
                18.f,
                Color(215, 225, 233)
            );
        }


        RectangleShape footer(
            Vector2f((float)GameHelper::WINDOW_W, 36.f)
        );

        footer.setPosition(0.f, 684.f);

        footer.setFillColor(
            Color(6, 10, 17, 245)
        );

        window.draw(footer);

        if (mission == 1)
        {
            drawText(
                "WASD / ARROWS: MOVE   |   F5: START QUIZ   |   1-4: ANSWER   |   ENTER: NEXT   |   R: RESTART   |   M: MAIN MENU   |   ESC: EXIT",
                11,
                Vector2f(20.f, 694.f),
                Color(155, 190, 205)
            );
        }
        else if (isActQuizMission())
        {
            drawText(
                "WASD / ARROWS: MOVE   |   F5: START QUIZ   |   1-4: ANSWER   |   ENTER: NEXT   |   PAGE UP/DOWN: MISSIONS   |   R: RESTART   |   M: MAIN MENU   |   ESC: EXIT",
                10,
                Vector2f(20.f, 694.f),
                Color(155, 190, 205)
            );
        }
        else
        {
            drawText(
                "WASD / ARROWS: MOVE   |   PAGE UP/DOWN: MISSIONS   |   F5: RUN   |   F6: STEP   |   R: RESTART   |   1-0: MISSIONS   |   M: MAIN MENU   |   ESC: EXIT",
                11,
                Vector2f(20.f, 694.f),
                Color(155, 190, 205)
            );
        }


        window.display();
    }

    return 0;
}