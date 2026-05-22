#include <mpi.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;

struct Job {
    int processingTime;
    int weight;
    int dueDate;
};

struct Instance {
    vector<Job> jobs;
};

struct Result {
    long long cost;
    vector<int> order;
};

long long calculateCost(const vector<int>& order, const vector<Job>& jobs) {
    long long currentTime = 0;
    long long totalCost = 0;

    for (int jobId : order) {
        currentTime += jobs[jobId].processingTime;

        long long tardiness = currentTime - jobs[jobId].dueDate;
        if (tardiness < 0) {
            tardiness = 0;
        }

        totalCost += (long long)jobs[jobId].weight * tardiness;
    }

    return totalCost;
}

vector<int> makeEddOrder(const vector<Job>& jobs) {
    vector<int> order;

    for (int i = 0; i < (int)jobs.size(); i++) {
        order.push_back(i);
    }

    sort(order.begin(), order.end(), [&](int a, int b) {
        if (jobs[a].dueDate == jobs[b].dueDate) {
            return jobs[a].processingTime < jobs[b].processingTime;
        }

        return jobs[a].dueDate < jobs[b].dueDate;
    });

    return order;
}

vector<int> makeWsptOrder(const vector<Job>& jobs) {
    vector<int> order;

    for (int i = 0; i < (int)jobs.size(); i++) {
        order.push_back(i);
    }

    sort(order.begin(), order.end(), [&](int a, int b) {
        double first = (double)jobs[a].processingTime / jobs[a].weight;
        double second = (double)jobs[b].processingTime / jobs[b].weight;
        return first < second;
    });

    return order;
}

void localSwapImprove(vector<int>& order, const vector<Job>& jobs) {
    bool improved = true;
    int n = (int)order.size();

    while (improved) {
        improved = false;
        long long oldCost = calculateCost(order, jobs);

        for (int i = 0; i < n - 1; i++) {
            swap(order[i], order[i + 1]);
            long long newCost = calculateCost(order, jobs);

            if (newCost < oldCost) {
                oldCost = newCost;
                improved = true;
            } else {
                swap(order[i], order[i + 1]);
            }
        }
    }
}

Result tabuSearch(const vector<Job>& jobs, int seed, int iterations) {
    int n = (int)jobs.size();
    mt19937 random(seed);

    vector<int> current;
    if (seed % 2 == 0) {
        current = makeEddOrder(jobs);
    } else {
        current = makeWsptOrder(jobs);
    }

    shuffle(current.begin(), current.end(), random);
    localSwapImprove(current, jobs);

    vector<int> best = current;
    long long currentCost = calculateCost(current, jobs);
    long long bestCost = currentCost;

    vector<vector<int> > tabuList(n, vector<int>(n, 0));
    int tabuLength = max(6, n / 4);

    for (int iteration = 1; iteration <= iterations; iteration++) {
        int bestI = -1;
        int bestJ = -1;
        long long bestMoveCost = -1;

        for (int tryNumber = 0; tryNumber < n * 5; tryNumber++) {
            int i = random() % n;
            int j = random() % n;

            if (i == j) {
                continue;
            }

            if (i > j) {
                swap(i, j);
            }

            int firstJob = current[i];
            int secondJob = current[j];

            swap(current[i], current[j]);
            long long moveCost = calculateCost(current, jobs);
            swap(current[i], current[j]);

            bool tabu = tabuList[firstJob][secondJob] > iteration;
            bool aspiration = moveCost < bestCost;

            if ((!tabu || aspiration) && (bestMoveCost == -1 || moveCost < bestMoveCost)) {
                bestMoveCost = moveCost;
                bestI = i;
                bestJ = j;
            }
        }

        if (bestI == -1) {
            continue;
        }

        int jobA = current[bestI];
        int jobB = current[bestJ];
        swap(current[bestI], current[bestJ]);
        currentCost = bestMoveCost;

        tabuList[jobA][jobB] = iteration + tabuLength + (random() % 9);
        tabuList[jobB][jobA] = tabuList[jobA][jobB];

        if (currentCost < bestCost) {
            bestCost = currentCost;
            best = current;
        }

        if (iteration % 400 == 0) {
            shuffle(current.begin(), current.end(), random);
            localSwapImprove(current, jobs);
            currentCost = calculateCost(current, jobs);
        }
    }

    Result result;
    result.cost = bestCost;
    result.order = best;
    return result;
}

vector<int> readNumbers(const string& fileName) {
    ifstream file(fileName.c_str());
    vector<int> numbers;
    int value;

    while (file >> value) {
        numbers.push_back(value);
    }

    return numbers;
}

int guessJobCount(const string& fileName) {
    if (fileName.find("wt40") != string::npos) return 40;
    if (fileName.find("wt50") != string::npos) return 50;
    if (fileName.find("wt100") != string::npos) return 100;
    return 0;
}

vector<Instance> readInstances(const string& fileName, int jobCount, int instanceLimit) {
    vector<int> numbers = readNumbers(fileName);
    vector<Instance> instances;

    if (numbers.empty()) {
        cerr << "Cannot read data file: " << fileName << endl;
        return instances;
    }

    if (jobCount <= 0) {
        jobCount = guessJobCount(fileName);
    }

    if (jobCount <= 0) {
        cerr << "Job count is unknown. Use 40, 50 or 100." << endl;
        return instances;
    }

    int numbersPerInstance = 3 * jobCount;
    int availableInstances = (int)numbers.size() / numbersPerInstance;

    if (instanceLimit > 0 && instanceLimit < availableInstances) {
        availableInstances = instanceLimit;
    }

    for (int instanceId = 0; instanceId < availableInstances; instanceId++) {
        int start = instanceId * numbersPerInstance;
        Instance instance;

        for (int i = 0; i < jobCount; i++) {
            Job job;
            job.processingTime = numbers[start + i];
            job.weight = numbers[start + jobCount + i];
            job.dueDate = numbers[start + 2 * jobCount + i];
            instance.jobs.push_back(job);
        }

        instances.push_back(instance);
    }

    return instances;
}

vector<long long> readBestKnown(const string& fileName) {
    vector<int> numbers = readNumbers(fileName);
    vector<long long> bestKnown;

    for (int value : numbers) {
        bestKnown.push_back(value);
    }

    return bestKnown;
}

void printOrder(const vector<int>& order) {
    for (int i = 0; i < (int)order.size(); i++) {
        if (i > 0) {
            cout << " ";
        }

        cout << order[i] + 1;
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank;
    int processCount;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processCount);

    if (argc < 2) {
        if (rank == 0) {
            cout << "Usage:" << endl;
            cout << "  mpirun -np 4 ./program data/wt40.txt 40 20 5000 data/wtopt40.txt" << endl;
            cout << endl;
            cout << "Arguments:" << endl;
            cout << "  data file, job count, instance count, iterations, best known file" << endl;
        }

        MPI_Finalize();
        return 0;
    }

    string dataFile = argv[1];
    int jobCount = 0;
    int instanceCount = 20;
    int iterations = 5000;
    string bestKnownFile = "";

    if (argc >= 3) jobCount = atoi(argv[2]);
    if (argc >= 4) instanceCount = atoi(argv[3]);
    if (argc >= 5) iterations = atoi(argv[4]);
    if (argc >= 6) bestKnownFile = argv[5];

    vector<Instance> instances = readInstances(dataFile, jobCount, instanceCount);
    vector<long long> bestKnown;

    if (bestKnownFile != "") {
        bestKnown = readBestKnown(bestKnownFile);
    }

    if (instances.empty()) {
        MPI_Finalize();
        return 1;
    }

    if (rank == 0) {
        cout << "instance;jobs;processes;best_cost;known_best;gap_percent;time_seconds;best_order" << endl;
    }

    for (int instanceId = 0; instanceId < (int)instances.size(); instanceId++) {
        MPI_Barrier(MPI_COMM_WORLD);
        double startTime = MPI_Wtime();

        int seed = 1234 + rank * 100000 + instanceId * 97;
        Result localResult = tabuSearch(instances[instanceId].jobs, seed, iterations);

        long long globalCost = 0;
        MPI_Reduce(&localResult.cost, &globalCost, 1, MPI_LONG_LONG, MPI_MIN, 0, MPI_COMM_WORLD);
        MPI_Bcast(&globalCost, 1, MPI_LONG_LONG, 0, MPI_COMM_WORLD);

        int candidateRank = processCount;
        if (localResult.cost == globalCost) {
            candidateRank = rank;
        }

        int bestRank = 0;
        MPI_Reduce(&candidateRank, &bestRank, 1, MPI_INT, MPI_MIN, 0, MPI_COMM_WORLD);
        MPI_Bcast(&bestRank, 1, MPI_INT, 0, MPI_COMM_WORLD);

        int n = (int)instances[instanceId].jobs.size();
        vector<int> bestOrder(n);

        if (rank == bestRank) {
            bestOrder = localResult.order;
        }

        MPI_Bcast(&bestOrder[0], n, MPI_INT, bestRank, MPI_COMM_WORLD);

        double endTime = MPI_Wtime();
        double elapsed = endTime - startTime;

        if (rank == 0) {
            long long known = -1;
            double gap = -1.0;

            if (instanceId < (int)bestKnown.size() && bestKnown[instanceId] > 0) {
                known = bestKnown[instanceId];
                gap = 100.0 * (double)(globalCost - known) / (double)known;
            }

            cout << instanceId + 1 << ";"
                 << n << ";"
                 << processCount << ";"
                 << globalCost << ";"
                 << known << ";"
                 << gap << ";"
                 << elapsed << ";";
            printOrder(bestOrder);
            cout << endl;
        }
    }

    MPI_Finalize();
    return 0;
}
