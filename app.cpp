#include "crow.h"
#include <string>
#include <stdexcept>
#include <stack>
#include <unordered_map>
#include <vector>
#include <queue>

struct Passenger {
    std::string name;
    int ticketNumber;
    int priority; 

    crow::json::wvalue toJson() const {
        return crow::json::wvalue{
            {"name", name},
            {"ticketNumber", ticketNumber},
            {"priority", priority}
        };
    }
};

struct BSTNode {
    Passenger data;
    BSTNode* left;
    BSTNode* right;
    BSTNode(const Passenger& p) : data(p), left(nullptr), right(nullptr) {}
};

class BST {
private:
    BSTNode* root;

    void insertNode(BSTNode*& node, const Passenger& passenger) {
        if (!node) {
            node = new BSTNode(passenger);
            return;
        }
        if (passenger.ticketNumber < node->data.ticketNumber) {
            insertNode(node->left, passenger);
        } else {
            insertNode(node->right, passenger);
        }
    }

    void getAllNodes(BSTNode* node, crow::json::wvalue::list& list) const {
        if (!node) return;
        getAllNodes(node->left, list);
        list.push_back(node->data.toJson());
        getAllNodes(node->right, list);
    }

    void clear(BSTNode* node) {
        if (!node) return;
        clear(node->left);
        clear(node->right);
        delete node;
    }

public:
    BST() : root(nullptr) {}
    ~BST() { clear(root); }

    void insert(const Passenger& passenger) {
        insertNode(root, passenger);
    }

    crow::json::wvalue getAll() const {
        crow::json::wvalue::list passengersList;
        getAllNodes(root, passengersList);
        return crow::json::wvalue{{"passengers", passengersList}};
    }
};

class CircularQueue {
private:
    static const int MAX_SIZE = 50;
    Passenger* passengers;
    int frontIndex;
    int rearIndex;
    int size;
    std::stack<Passenger> undoStack;
    std::unordered_map<int, Passenger> passengerMap;

public:
    CircularQueue() : frontIndex(0), rearIndex(-1), size(0) {
        passengers = new Passenger[MAX_SIZE];
    }

    ~CircularQueue() {
        delete[] passengers;
    }

    void enqueue(const Passenger& passenger) {
        if (size == MAX_SIZE) {
            throw std::runtime_error("Queue is full");
        }
        rearIndex = (rearIndex + 1) % MAX_SIZE;
        passengers[rearIndex] = passenger;
        size++;
        undoStack.push(passenger);
        passengerMap[passenger.ticketNumber] = passenger;
    }

    Passenger dequeue() {
        if (isEmpty()) {
            throw std::runtime_error("Queue is empty");
        }
        Passenger result = passengers[frontIndex];
        frontIndex = (frontIndex + 1) % MAX_SIZE;
        size--;
        passengerMap.erase(result.ticketNumber);
        return result;
    }

    Passenger front() const {
        if (isEmpty()) {
            throw std::runtime_error("Queue is empty");
        }
        return passengers[frontIndex];
    }

    bool isEmpty() const {
        return size == 0;
    }

    Passenger undo() {
        if (undoStack.empty()) {
            throw std::runtime_error("Nothing to undo");
        }
        Passenger last = undoStack.top();
        undoStack.pop();
        for (int i = 0; i < size; i++) {
            int index = (frontIndex + i) % MAX_SIZE;
            if (passengers[index].ticketNumber == last.ticketNumber) {
                for (int j = i; j < size - 1; j++) {
                    passengers[(frontIndex + j) % MAX_SIZE] = passengers[(frontIndex + j + 1) % MAX_SIZE];
                }
                rearIndex = (rearIndex - 1 + MAX_SIZE) % MAX_SIZE;
                size--;
                passengerMap.erase(last.ticketNumber);
                return last;
            }
        }
        throw std::runtime_error("Undo failed - passenger not found");
    }

    crow::json::wvalue getAll() const {
        crow::json::wvalue::list passengersList;
        for (int i = 0; i < size; i++) {
            passengersList.push_back(passengers[(frontIndex + i) % MAX_SIZE].toJson());
        }
        return crow::json::wvalue{{"passengers", passengersList}};
    }

    crow::json::wvalue searchPassenger(int ticketNumber) const {
        auto it = passengerMap.find(ticketNumber);
        if (it != passengerMap.end()) {
            return it->second.toJson();
        }
        return crow::json::wvalue{{"error", "Passenger not found"}};
    }
};

class Deque {
private:
    struct Node {
        Passenger data;
        Node* prev;
        Node* next;
        Node(const Passenger& p) : data(p), prev(nullptr), next(nullptr) {}
    };
    Node* frontNode;
    Node* rearNode;
    std::unordered_map<int, Passenger> passengerMap;

public:
    Deque() : frontNode(nullptr), rearNode(nullptr) {}
    ~Deque() {
        while (frontNode) {
            Node* temp = frontNode;
            frontNode = frontNode->next;
            delete temp;
        }
    }

    void pushFront(const Passenger& passenger) {
        Node* newNode = new Node(passenger);
        if (!frontNode) {
            frontNode = rearNode = newNode;
        } else {
            newNode->next = frontNode;
            frontNode->prev = newNode;
            frontNode = newNode;
        }
        passengerMap[passenger.ticketNumber] = passenger;
    }

    void pushBack(const Passenger& passenger) {
        Node* newNode = new Node(passenger);
        if (!rearNode) {
            frontNode = rearNode = newNode;
        } else {
            rearNode->next = newNode;
            newNode->prev = rearNode;
            rearNode = newNode;
        }
        passengerMap[passenger.ticketNumber] = passenger;
    }

    Passenger popFront() {
        if (isEmpty()) {
            throw std::runtime_error("Deque is empty");
        }
        Node* temp = frontNode;
        Passenger result = temp->data;
        frontNode = frontNode->next;
        if (frontNode) {
            frontNode->prev = nullptr;
        } else {
            rearNode = nullptr;
        }
        passengerMap.erase(result.ticketNumber);
        delete temp;
        return result;
    }

    Passenger popBack() {
        if (isEmpty()) {
            throw std::runtime_error("Deque is empty");
        }
        Node* temp = rearNode;
        Passenger result = temp->data;
        rearNode = rearNode->prev;
        if (rearNode) {
            rearNode->next = nullptr;
        } else {
            frontNode = nullptr;
        }
        passengerMap.erase(result.ticketNumber);
        delete temp;
        return result;
    }

    bool isEmpty() const {
        return frontNode == nullptr;
    }

    crow::json::wvalue getAll() const {
        crow::json::wvalue::list passengersList;
        Node* current = frontNode;
        while (current) {
            passengersList.push_back(current->data.toJson());
            current = current->next;
        }
        return crow::json::wvalue{{"passengers", passengersList}};
    }

    crow::json::wvalue searchPassenger(int ticketNumber) const {
        auto it = passengerMap.find(ticketNumber);
        if (it != passengerMap.end()) {
            return it->second.toJson();
        }
        return crow::json::wvalue{{"error", "Passenger not found"}};
    }
};

class BusGraph {
private:
    std::unordered_map<std::string, std::vector<std::pair<std::string, int>>> adjList; 

public:
    void addEdge(const std::string& from, const std::string& to, int distance) {
        adjList[from].push_back({to, distance});
        adjList[to].push_back({from, distance}); 
    }

    crow::json::wvalue findShortestPath(const std::string& start, const std::string& end) {
        if (adjList.find(start) == adjList.end() || adjList.find(end) == adjList.end()) {
            return crow::json::wvalue{{"error", "Invalid start or end station"}};
        }

        std::unordered_map<std::string, int> distances;
        std::unordered_map<std::string, std::string> previous;
        std::priority_queue<std::pair<int, std::string>, std::vector<std::pair<int, std::string>>, std::greater<>> pq;
        for (const auto& node : adjList) {
            distances[node.first] = std::numeric_limits<int>::max();
        }
        distances[start] = 0;
        pq.push({0, start});

        while (!pq.empty()) {
            std::string current = pq.top().second;
            int dist = pq.top().first;
            pq.pop();

            if (dist > distances[current]) continue;

            for (const auto& neighbor : adjList[current]) {
                int newDist = distances[current] + neighbor.second;
                if (newDist < distances[neighbor.first]) {
                    distances[neighbor.first] = newDist;
                    previous[neighbor.first] = current;
                    pq.push({newDist, neighbor.first});
                }
            }
        }

        if (distances[end] == std::numeric_limits<int>::max()) {
            return crow::json::wvalue{{"error", "No path exists"}};
        }

        std::vector<std::string> path;
        std::string current = end;
        while (current != start) {
            path.push_back(current);
            current = previous[current];
        }
        path.push_back(start);
        std::reverse(path.begin(), path.end());

        crow::json::wvalue::list pathList;
        for (const auto& station : path) {
            pathList.push_back(station);
        }
        return crow::json::wvalue{
            {"path", pathList},
            {"distance", distances[end]}
        };
    }
};

int main() {
    crow::SimpleApp app;
    CircularQueue busQueue;
    BST passengerTree;     
    Deque priorityQueue;  
    BusGraph busRoutes;

    busRoutes.addEdge("Cairo", "Alexandria", 200);
    busRoutes.addEdge("Cairo", "Giza", 20);
    busRoutes.addEdge("Giza", "Alexandria", 180);
    busRoutes.addEdge("Alexandria", "Mansoura", 150);

    CROW_ROUTE(app, "/enqueue").methods("POST"_method)([&busQueue, &passengerTree](const crow::request& req) {
        auto json = crow::json::load(req.body);
        if (!json) {
            return crow::response(400, "Invalid JSON");
        }
        try {
            Passenger passenger{json["name"].s(), (int)json["ticketNumber"].i(), (int)json["priority"].i()};
            busQueue.enqueue(passenger);
            passengerTree.insert(passenger);
            return crow::response(200, busQueue.getAll());
        } catch (const std::exception& e) {
            return crow::response(400, std::string("Error: ") + e.what());
        }
    });

    CROW_ROUTE(app, "/dequeue")([&busQueue]() {
        try {
            Passenger passenger = busQueue.dequeue();
            return crow::response(200, passenger.toJson());
        } catch (const std::runtime_error& e) {
            return crow::response(400, e.what());
        }
    });

    CROW_ROUTE(app, "/front")([&busQueue]() {
        try {
            Passenger passenger = busQueue.front();
            return crow::response(200, passenger.toJson());
        } catch (const std::runtime_error& e) {
            return crow::response(400, e.what());
        }
    });

    CROW_ROUTE(app, "/queue")([&busQueue]() {
        return crow::response(200, busQueue.getAll());
    });

    CROW_ROUTE(app, "/undo")([&busQueue]() {
        try {
            Passenger passenger = busQueue.undo();
            return crow::response(200, passenger.toJson());
        } catch (const std::runtime_error& e) {
            return crow::response(400, e.what());
        }
    });

    CROW_ROUTE(app, "/search/<int>")([&busQueue](int ticketNumber) {
        return crow::response(200, busQueue.searchPassenger(ticketNumber));
    });

    CROW_ROUTE(app, "/sorted-passengers")([&passengerTree]() {
        return crow::response(200, passengerTree.getAll());
    });

    CROW_ROUTE(app, "/enqueue-vip").methods("POST"_method)([&priorityQueue, &passengerTree](const crow::request& req) {
        auto json = crow::json::load(req.body);
        if (!json) {
            return crow::response(400, "Invalid JSON");
        }
        try {
            Passenger passenger{json["name"].s(), (int)json["ticketNumber"].i(), (int)json["priority"].i()};
            priorityQueue.pushFront(passenger);
            passengerTree.insert(passenger);
            return crow::response(200, priorityQueue.getAll());
        } catch (const std::exception& e) {
            return crow::response(400, std::string("Error: ") + e.what());
        }
    });

    CROW_ROUTE(app, "/enqueue-regular").methods("POST"_method)([&priorityQueue, &passengerTree](const crow::request& req) {
        auto json = crow::json::load(req.body);
        if (!json) {
            return crow::response(400, "Invalid JSON");
        }
        try {
            Passenger passenger{json["name"].s(), (int)json["ticketNumber"].i(), (int)json["priority"].i()};
            priorityQueue.pushBack(passenger);
            passengerTree.insert(passenger);
            return crow::response(200, priorityQueue.getAll());
        } catch (const std::exception& e) {
            return crow::response(400, std::string("Error: ") + e.what());
        }
    });

    CROW_ROUTE(app, "/dequeue-vip")([&priorityQueue]() {
        try {
            Passenger passenger = priorityQueue.popFront();
            return crow::response(200, passenger.toJson());
        } catch (const std::runtime_error& e) {
            return crow::response(400, e.what());
        }
    });

    CROW_ROUTE(app, "/dequeue-regular")([&priorityQueue]() {
        try {
            Passenger passenger = priorityQueue.popBack();
            return crow::response(200, passenger.toJson());
        } catch (const std::runtime_error& e) {
            return crow::response(400, e.what());
        }
    });

    CROW_ROUTE(app, "/priority-queue")([&priorityQueue]() {
        return crow::response(200, priorityQueue.getAll());
    });

    CROW_ROUTE(app, "/routes/<string>/<string>")([&busRoutes](const std::string& start, const std::string& end) {
        return crow::response(200, busRoutes.findShortestPath(start, end));
    });

    app.port(8080).multithreaded().run();
    return 0;
}