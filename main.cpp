#include "config.h"
#include "package.h"

#include "agentFactory.h"
#include "agent.h"

#include "IMapGenerator.h"
#include "FileMapLoader.h"
#include "ProceduralMapGenerator.h"

#include "map.h"
#include "mapGen.h" 

#include <iostream>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <limits>

using namespace std;

static int rndInt(int a, int b) {
    return a + (rand() % (b - a + 1));
}

static bool samePos(const Pos& a, const Pos& b) {
    return a.r == b.r && a.c == b.c;
}

static int ceilDiv(int a, int b) {
    if (b <= 0) return 0;
    return (a + b - 1) / b;
}

static int estimateDeliveryTicks(const Map& m, Agent* a, const Pos& from, const Pos& dest) {
    const int distDirect = bfsDistance(m, from, dest, a->ignoreWalls());
    if (distDirect < 0) return -1;

    const int sp = max(1, a->getSpeed());
    const int drain = a->batteryDrainPerTick();
    const int maxB = a->getMaxBattery();
    const int chg = a->chargePerTick();

    const int directTicks = ceilDiv(distDirect, sp);
    const int needDirect = directTicks * drain;
    const int batNow = a->getBattery();

    if (batNow >= needDirect + drain) return directTicks;

    // cautam cea mai apropiata S sau B
    Pos best = m.base;
    int bestDist = bfsDistance(m, from, m.base, a->ignoreWalls());
    if (bestDist < 0) return -1;
    for (auto s : m.stations) {
        int d = bfsDistance(m, from, s, a->ignoreWalls());
        if (d >= 0 && d < bestDist) {
            bestDist = d;
            best = s;
        }
    }

    const int toChargeTicks = ceilDiv(bestDist, sp);
    int batAtCharge = batNow - toChargeTicks * drain;
    if (batAtCharge < 0) batAtCharge = 0; // pe B sau S nu moare, intra pe CHARGING

    const int dist2 = bfsDistance(m, best, dest, a->ignoreWalls());
    if (dist2 < 0) return -1;
    const int ticks2 = ceilDiv(dist2, sp);
    const int need2 = ticks2 * drain;

    const int needBattery = min(maxB, need2 + drain);
    int chargeTicks = 0;
    if (batAtCharge < needBattery) {
        chargeTicks = ceilDiv(needBattery - batAtCharge, chg);
    }

    return toChargeTicks + chargeTicks + ticks2;
}

int main() {
    srand((unsigned)time(nullptr));

    // prindem exception pentru a raporta erorile de incarcare fisier sau configurare
    try {
        Config cfg = Config::load("simulation_setup.txt");

        IMapGenerator* gen = nullptr;
        if (cfg.mapMode == "PROCEDURAL") gen = new ProceduralMapGenerator();
        else gen = new FileMapLoader("map.txt");

        Map m = gen->generate(cfg);
        delete gen;

        cout << "Harta incarcata:\n";
        m.print();
        cout << "Validare BFS: " << (validateConnectivity(m) ? "OK" : "NU") << "\n\n";

        // agenti
        vector<Agent*> agents;
        for (int i = 0; i < cfg.drones; i++)   agents.push_back(createAgent(KIND_DRONE,   m.base.r, m.base.c));
        for (int i = 0; i < cfg.robots; i++)   agents.push_back(createAgent(KIND_ROBOT,   m.base.r, m.base.c));
        for (int i = 0; i < cfg.scooters; i++) agents.push_back(createAgent(KIND_SCOOTER, m.base.r, m.base.c));

        for (auto a : agents) 
            a->initBatteryFull();

        // tracking pt blocaje
        vector<Pos> lastPos(agents.size());
        vector<int> stuckCount(agents.size(), 0);
        for (size_t i = 0; i < agents.size(); i++) lastPos[i] = agents[i]->getPos();

        vector<Package> packages;
        int nextId = 1;
        int remaining = cfg.totalPackages;

        long long operatingCost = 0;
        int lastDeliveredTick = -1;

        const int LIMITA_ACCEPTATA = 0;
        const int LIMITA_BLOCAT = 15;

        const int ABANDON_LIMIT = 0;

        const int NO_PROGRESS_GAP = 80;

        for (int tick = 0; tick < cfg.maxTicks; tick++) {

            // consideram activ MOVING sau CHARGING, nu IDLE
            for (auto a : agents) {
                AgentState st = a->getState();
                if (st != DEAD && st != IDLE) {
                    operatingCost += a->costPerTick();
                }
            }

            // spawn pachete
            if (remaining > 0 && tick % cfg.spawnFrequency == 0) {
                Package p;
                p.id = nextId++;
                p.status = WAITING;

                int idx = std::rand() % (int)m.destinations.size();
                p.dest = m.destinations[idx];

                p.reward = rndInt(200, 800);
                p.spawnTick = tick;
                p.deadlineTick = tick + rndInt(10, 20);
                p.deliveredTick = -1;

                packages.push_back(p);
                remaining--;

                cout << "[Tick " << tick << "] Spawn package #" << p.id << " -> D(" << p.dest.r << "," << p.dest.c << ")" << " reward=" << p.reward << " deadline=" << p.deadlineTick << "\n";
            }

            
            // daca un agent are un pachet asignat, dar profitul marginal ramas este negativ,
            // e mai bine sa renuntam si sa platim doar -200 decat sa tinem agentul activ sute de tick uri
            for (auto a : agents) {
                if (a->getState() == DEAD) continue;
                if (!a->hasTask()) continue;

                int pid = a->getTaskPackageId();
                Package* pp = nullptr;
                for (auto& p : packages) {
                    if (p.id == pid) { pp = &p; break; }
                }
                if (!pp) {
                    a->clearTask();
                    continue;
                }
                if (pp->status != ASSIGNED) {
                    a->clearTask();
                    continue;
                }

                int remTicks = estimateDeliveryTicks(m, a, a->getPos(), pp->dest);
                if (remTicks < 0) {
                    pp->status = EXPIRED;
                    a->clearTask();
                    continue;
                }

                int eta = tick + remTicks;
                bool late = (eta > pp->deadlineTick);
                int latePenalty = late ? 50 : 0;
                int remCost = remTicks * a->costPerTick();
                int remScore = pp->reward + 200 - remCost - latePenalty;

                if (remScore < ABANDON_LIMIT) {
                    pp->status = EXPIRED;
                    a->clearTask();
                }
            }

            // early stop daca nu s au livrat pachete in ultimele early_stop_gap tickuri
            for (size_t ai = 0; ai < agents.size(); ai++) {
                Agent* a = agents[ai];
                if (a->getState() == DEAD) continue;

                Pos now = a->getPos();
                if (samePos(now, lastPos[ai])) stuckCount[ai]++;
                else stuckCount[ai] = 0;
                lastPos[ai] = now;

                if (a->hasTask() && stuckCount[ai] >= LIMITA_BLOCAT) {
                    int pid = a->getTaskPackageId();
                    for (auto& p : packages) {
                        if (p.id == pid && p.status == ASSIGNED) {
                            p.status = WAITING;
                            break;
                        }
                    }
                    a->clearTask();
                    stuckCount[ai] = 0;
                }
            }

            // nu agentii isi iau pachetele, ci asignam noi pachetele agentilor cu cel mai bun scor
            for (auto& p : packages) {
                if (p.status != WAITING) continue;

                Agent* bestA = nullptr;
                int bestScore = numeric_limits<int>::min();
                int bestSlack = numeric_limits<int>::max();

                for (auto a : agents) {
                    if (a->getState() == DEAD) continue;
                    if (!a->hasFreeCapacity()) continue;

                    int travelTicks = estimateDeliveryTicks(m, a, a->getPos(), p.dest);
                    if (travelTicks < 0) continue;

                    int eta = tick + travelTicks;
                    bool isLate = (eta > p.deadlineTick);
                    int latePenalty = isLate ? 50 : 0;
                    int tripCost = travelTicks * a->costPerTick();

                    int score = p.reward + 200 - tripCost - latePenalty;
                    int slack = p.deadlineTick - eta;

                    if (score > bestScore ||
                        (score == bestScore && slack > 0 && slack < bestSlack)) {
                        bestScore = score;
                        bestSlack = slack;
                        bestA = a;
                    }
                }

                if (!bestA || bestScore < LIMITA_ACCEPTATA) {
                    continue;
                }

                p.status = ASSIGNED;
                if (!bestA->assignTask(p.id, p.dest)) {
                    p.status = WAITING;
                }
            }

            // step + delivery
            for (auto a : agents) {
                if (a->getState() == DEAD) continue;

                a->step(m);

                if (a->reachedTaskDest()) {
                    int pid = a->getTaskPackageId();
                    for (auto& p : packages) {
                        if (p.id == pid && p.status == ASSIGNED) {
                            p.status = DELIVERED;
                            p.deliveredTick = tick;
                            lastDeliveredTick = tick;

                            cout << "[Tick " << tick << "] Package #" << pid << " DELIVERED" << (tick > p.deadlineTick ? " (LATE)" : "") << "\n";
                            break;
                        }
                    }
                    a->popDeliveredTask();
                }
            }

            // status
            if (tick % 50 == 0) {
                int w = 0, asg = 0, del = 0;
                for (auto& p : packages) {
                    if (p.status == WAITING) w++;
                    else if (p.status == ASSIGNED) asg++;
                    else if (p.status == DELIVERED) del++;
                }
                int dead = 0;
                for (auto a : agents) if (a->getState() == DEAD) dead++;

                cout << "STATUS tick " << tick << "\n";
                cout << "Packages: waiting = " << w << " assigned = " << asg << " delivered = " << del << "\n";
                cout << "Agents dead = " << dead << "\n";
            }

            // stop rapid daca nu mai exista niciun agent viu 
            {
                bool anyAlive = false;
                for (auto a : agents) {
                    if (a->getState() != DEAD) { anyAlive = true; break; }
                }
                if (!anyAlive) {
                    cout << "Simularea s-a terminat (toti agentii sunt DEAD, nu se mai pot face livrari).\n";
                    break;
                }
            }

            if ((lastDeliveredTick == -1 && tick >= NO_PROGRESS_GAP) ||
                (lastDeliveredTick != -1 && tick - lastDeliveredTick >= NO_PROGRESS_GAP)) {

                for (auto& p : packages) {
                    if (p.status != ASSIGNED) continue;
                    bool carried = false;
                    for (auto a : agents) {
                        if (a->getState() == DEAD) continue;
                        if (a->hasTask() && a->getTaskPackageId() == p.id) { carried = true; break; }
                    }
                    if (!carried) p.status = WAITING;
                }

                bool anyInFlight = false;
                for (auto a : agents) {
                    if (a->getState() == DEAD) continue;
                    if (a->hasTask()) { anyInFlight = true; break; }
                }

                bool anyPotential = false;
                for (auto a : agents) {
                    if (a->getState() == DEAD) continue;
                    if (!a->hasFreeCapacity()) continue;

                    Pos ap = a->getPos();
                    for (auto& p : packages) {
                        if (p.status != WAITING) continue;

                        int travelTicks = estimateDeliveryTicks(m, a, ap, p.dest);
                        if (travelTicks < 0) continue;

                        int eta = tick + travelTicks;
                        bool isLate = (eta > p.deadlineTick);

                        int latePenalty = isLate ? 50 : 0;
                        int tripCost = travelTicks * a->costPerTick();
                        int baseScore = p.reward + 200 - tripCost - latePenalty;

                        if (baseScore >= LIMITA_ACCEPTATA) { anyPotential = true; break; }
                    }
                    if (anyPotential) break;
                }

                if (remaining == 0 && !anyInFlight && !anyPotential) {
                    cout << "Simularea s-a terminat (nu mai exista livrari posibile; oprim ca sa nu mai platim costuri).\n";
                    break;
                }
            }

            // conditii de stop; daca nu mai sunt pachete de procesat, exit mai devreme
            if (remaining == 0) {
                bool anyActive = false;
                for (auto& p : packages) {
                    if (p.status == WAITING || p.status == ASSIGNED) { anyActive = true; break; }
                }

                if (!anyActive) {
                    cout << "Simularea s-a terminat (nu mai sunt pachete active).\n";
                    break;
                }
            }
        }

        // scoring
        long long totalReward = 0;
        long long penaltyDead = 0;
        long long penaltyUndelivered = 0;
        long long penaltyLate = 0;

        int delivered = 0, late = 0, undelivered = 0;
        int deadAgents = 0;

        for (auto a : agents) if (a->getState() == DEAD) deadAgents++;
        penaltyDead = 500LL * deadAgents; 

        for (auto& p : packages) {
            if (p.status == DELIVERED) {
                delivered++;
                totalReward += p.reward;
                if (p.deliveredTick > p.deadlineTick) {
                    late++;
                    penaltyLate += 50;
                }
            } else {
                undelivered++;
                penaltyUndelivered += 200;
            }
        }

        long long profit = totalReward - operatingCost - penaltyDead - penaltyUndelivered - penaltyLate;

        cout << "\n REZULTAT FINAL\n";
        cout << "Delivered: " << delivered << " / " << (int)packages.size() << "\n";
        cout << "Late delivered: " << late << "\n";
        cout << "Undelivered: " << undelivered << "\n";
        cout << "Agents dead: " << deadAgents << "\n";
        cout << "Total reward: " << totalReward << "\n";
        cout << "Operating cost: " << operatingCost << "\n";
        cout << "Penalties: deadAgents=" << penaltyDead<< " undelivered=" << penaltyUndelivered<< " late=" << penaltyLate << "\n";
        cout << "PROFIT FINAL: " << profit << "\n";

        // creare fisier final de raport
        ofstream fout("simulation.txt");
        fout << "HiveMind Simulation Raport\n";
        fout << "Map mode: " << cfg.mapMode << "\n";
        fout << "Delivered: " << delivered << " / " << (int)packages.size() << "\n";
        fout << "Late delivered: " << late << "\n";
        fout << "Undelivered: " << undelivered << "\n";
        fout << "Agents dead: " << deadAgents << "\n";
        fout << "Total reward: " << totalReward << "\n";
        fout << "Operating cost: " << operatingCost << "\n";
        fout << "Penalty dead agents: " << penaltyDead << "\n";
        fout << "Penalty undelivered: " << penaltyUndelivered << "\n";
        fout << "Penalty late: " << penaltyLate << "\n";
        fout << "Final profit: " << profit << "\n";
        fout.close();

        for (auto a : agents) delete a;

    } catch (const exception& e) {
        cout << "Eroare: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
