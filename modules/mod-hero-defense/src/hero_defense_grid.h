/*
 * Hero Defense - mrizka areny a hledani cesty (A*).
 *
 * Tento soubor zamerne nezavisi na serveru, aby se dal testovat samostatne.
 * Souradnice bunky: col = sloupec (0 .. HD_COLS-1, napric arenou),
 *                   row = rada    (0 .. HD_ROWS-1, rada 0 je u vychodu k hradu).
 */

#ifndef HERO_DEFENSE_GRID_H
#define HERO_DEFENSE_GRID_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <queue>
#include <vector>

namespace HeroDefense
{
    enum
    {
        HD_COLS = 15,
        HD_ROWS = 25
    };

    struct HdCell
    {
        int col;
        int row;

        HdCell() : col(0), row(0) {}
        HdCell(int c, int r) : col(c), row(r) {}

        bool operator==(HdCell const& o) const { return col == o.col && row == o.row; }
        bool operator!=(HdCell const& o) const { return !(*this == o); }
    };

    class HdGrid
    {
    public:
        HdGrid() : m_blocked(HD_COLS * HD_ROWS, 0) {}

        // Bunka, kde se jednotky objevuji (vzdaleny konec areny, uprostred).
        static HdCell SpawnCell() { return HdCell(HD_COLS / 2, HD_ROWS - 1); }
        // Bunka, kterou jednotky arenu opousteji (konec u hradu, uprostred).
        static HdCell ExitCell() { return HdCell(HD_COLS / 2, 0); }

        static bool InBounds(HdCell const& c)
        {
            return c.col >= 0 && c.col < HD_COLS && c.row >= 0 && c.row < HD_ROWS;
        }

        bool IsBlocked(HdCell const& c) const
        {
            return !InBounds(c) || m_blocked[Index(c)] != 0;
        }

        void Clear() { std::fill(m_blocked.begin(), m_blocked.end(), 0); }

        // Zkusi bunku obsadit. Vrati false a nic nezmeni, pokud je bunka mimo
        // arenu, uz obsazena, je to spawn nebo vychod, nebo by obsazeni uplne
        // uzavrelo cestu ze spawnu k vychodu.
        bool TryBlock(HdCell const& c)
        {
            if (!InBounds(c) || m_blocked[Index(c)])
                return false;
            if (c == SpawnCell() || c == ExitCell())
                return false;

            m_blocked[Index(c)] = 1;
            std::vector<HdCell> path;
            if (!FindPath(SpawnCell(), ExitCell(), path))
            {
                m_blocked[Index(c)] = 0;
                return false;
            }
            return true;
        }

        void Unblock(HdCell const& c)
        {
            if (InBounds(c))
                m_blocked[Index(c)] = 0;
        }

        // A* s osmi smery. Diagonalou se nesmi "riznout roh" obsazene bunky.
        // Startovni bunka se bere jako pruchozi, i kdyby byla obsazena (jednotka
        // v ni uz stoji). Vysledek obsahuje vsechny bunky od startu po cil.
        bool FindPath(HdCell const& start, HdCell const& goal, std::vector<HdCell>& outPath) const
        {
            outPath.clear();
            if (!InBounds(start) || !InBounds(goal) || IsBlocked(goal))
                return false;

            int const total = HD_COLS * HD_ROWS;
            std::vector<float> cost(total, -1.0f);
            std::vector<int> parent(total, -1);
            std::vector<uint8_t> closed(total, 0);

            typedef std::pair<float, int> Node; // (odhad celkove ceny, index)
            std::priority_queue<Node, std::vector<Node>, std::greater<Node> > open;

            int const startIdx = Index(start);
            int const goalIdx = Index(goal);
            cost[startIdx] = 0.0f;
            open.push(Node(Heuristic(start, goal), startIdx));

            static int const dc[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
            static int const dr[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

            while (!open.empty())
            {
                int const cur = open.top().second;
                open.pop();
                if (closed[cur])
                    continue;
                closed[cur] = 1;
                if (cur == goalIdx)
                    break;

                HdCell const c(cur % HD_COLS, cur / HD_COLS);
                for (int i = 0; i < 8; ++i)
                {
                    HdCell const n(c.col + dc[i], c.row + dr[i]);
                    if (IsBlocked(n))
                        continue;

                    bool const diagonal = i >= 4;
                    if (diagonal && (IsBlocked(HdCell(c.col + dc[i], c.row)) || IsBlocked(HdCell(c.col, c.row + dr[i]))))
                        continue;

                    int const ni = Index(n);
                    if (closed[ni])
                        continue;

                    float const g = cost[cur] + (diagonal ? 1.41421356f : 1.0f);
                    if (cost[ni] < 0.0f || g < cost[ni])
                    {
                        cost[ni] = g;
                        parent[ni] = cur;
                        open.push(Node(g + Heuristic(n, goal), ni));
                    }
                }
            }

            if (cost[goalIdx] < 0.0f)
                return false;

            for (int i = goalIdx; i != -1; i = parent[i])
                outPath.push_back(HdCell(i % HD_COLS, i / HD_COLS));
            std::reverse(outPath.begin(), outPath.end());
            return true;
        }

        // Vyhodi z cesty mezilehle bunky, ktere lezi na primce mezi sousedy,
        // takze zustanou jen start, zatacky a cil. Jednotka pak jde plynule.
        static void Simplify(std::vector<HdCell>& path)
        {
            if (path.size() < 3)
                return;

            std::vector<HdCell> out;
            out.push_back(path[0]);
            for (size_t i = 1; i + 1 < path.size(); ++i)
            {
                int const dc1 = path[i].col - path[i - 1].col;
                int const dr1 = path[i].row - path[i - 1].row;
                int const dc2 = path[i + 1].col - path[i].col;
                int const dr2 = path[i + 1].row - path[i].row;
                if (dc1 != dc2 || dr1 != dr2)
                    out.push_back(path[i]);
            }
            out.push_back(path.back());
            path.swap(out);
        }

    private:
        static int Index(HdCell const& c) { return c.row * HD_COLS + c.col; }

        static float Heuristic(HdCell const& a, HdCell const& b)
        {
            float const dx = float(std::abs(a.col - b.col));
            float const dy = float(std::abs(a.row - b.row));
            return (dx + dy) - 0.58578644f * std::min(dx, dy);
        }

        std::vector<uint8_t> m_blocked;
    };
}

#endif
