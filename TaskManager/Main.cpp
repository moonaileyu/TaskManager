#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>

class Task
{
public:
    int id;
    std::string description;
    bool isDone;

    Task(int i, std::string d, bool status = false)
    {
        id = i;
        description = d;
        isDone = status;
    }
};

class TaskManager
{
private:
    std::vector<Task> tasks;
    int nextId = 1;
    std::mutex m;
    std::atomic<bool> keepRunning;
    std::thread show;

    void showTasks()
    {
        while (keepRunning)
        {
            std::this_thread::sleep_for(std::chrono::seconds(3));
            int completed = 0;

            {
                std::lock_guard<std::mutex> lock(m);
                for (const Task& task : tasks)
                {
                    if (task.isDone)
                    {
                        completed++;
                    }
                }
            }

            std::cout << "\n(Thread) Completed tasks: " << completed << "\n";
        }
    }

public:
    TaskManager()
    {
        keepRunning = true;
        show = std::thread(&TaskManager::showTasks, this);
    }

    ~TaskManager()
    {
        keepRunning = false;

        if (show.joinable())
        {
            show.join();
        }
    }

    bool isEmpty() const
    {
        return tasks.empty();
    }

    void addTask(const std::string& desc)
    {
        std::lock_guard<std::mutex> lock(m);
        tasks.push_back(Task(nextId, desc, false));
        nextId++;
        std::cout << "Task added\n";
    }

    void markTask(int id)
    {
        std::lock_guard<std::mutex> lock(m);

        for (Task& task : tasks)
        {
            if (task.id == id)
            {
                if (!task.isDone)
                {
                    task.isDone = true;
                    std::cout << "Task " << id << " completed\n";
                }
                else
                {
                    std::cout << "Task already completed\n";
                }
                return;
            }
        }

        std::cout << "Task not found\n";
    }

    void saveFile(const std::string& filename)
    {
        std::lock_guard<std::mutex> lock(m);
        std::ofstream file(filename);

        if (!file.is_open())
        {
            std::cout << "Error opening file\n";
            return;
        }

        for (const Task& task : tasks)
        {
            file << task.id << " " << task.isDone << " " << task.description << "\n";
        }

        std::cout << "Tasks saved\n";
    }

    void file(const std::string& filename)
    {
        std::lock_guard<std::mutex> lock(m);
        std::ifstream file(filename);

        if (!file.is_open())
        {
            std::cout << "File not found\n";
            return;
        }

        tasks.clear();

        int id;
        bool done;
        std::string desc;

        while (file >> id >> done)
        {
            file.ignore();
            std::getline(file, desc);

            tasks.push_back(Task(id, desc, done));

            if (id >= nextId)
            {
                nextId = id + 1;
            }
        }

        std::cout << "Tasks loaded\n";
    }

    void printTasks()
    {
        std::lock_guard<std::mutex> lock(m);

        std::cout << "\n - Task List - \n";

        if (tasks.empty())
        {
            std::cout << "Empty\n";
            return;
        }

        for (const Task& task : tasks)
        {
            std::cout << "(" << (task.isDone ? "X" : " ") << ") " << task.id << " - " << task.description << "\n";
        }
    }
};

int main()
{
    TaskManager manager;
    std::string filename = "tasks.txt";

    std::cout << "Program started\n";

    manager.file(filename);

    if (manager.isEmpty())
    {
        manager.addTask("Buy groceries");
        manager.addTask("Feed the dog");
        manager.addTask("Do homework");
    }

    manager.printTasks();

    std::this_thread::sleep_for(std::chrono::seconds(4));

    manager.markTask(1);
    manager.markTask(3);

    manager.printTasks();

    std::this_thread::sleep_for(std::chrono::seconds(4));

    manager.saveFile(filename);

    std::cout << "Program finished\n";
    return 0;
}