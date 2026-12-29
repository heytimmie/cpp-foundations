#include <cstdio>
#include <cstdint>
#include <vector>

using Entity = uint32_t;
const Entity NULL_ENTITY = 0;

// Components
struct Position
{
    float x, y, z;
};

struct Velocity
{
    float x, y, z;
};

// 8 bits for generation, 24 bits for index
// my head hurts

// sparse: [ UINT32_MAX, 0 ]    size 2, indexed by entity index
// dense:  [ a ] size 1,        packed list of owners
// data:   [ {1.0, 2.0} ]       size 1, packed list of components

uint32_t entity_index(Entity e)
{
    return e & 0x00FFFFFF;
}

uint32_t entity_generation(Entity e)
{
    return e >> 24;
}

uint32_t make_entity(uint32_t index, uint32_t generation)
{
    return generation << 24 | index;
}

template <typename T> class Pool
{
  public:
    bool has(Entity e) const
    {
        uint32_t index = entity_index(e);
        return index < sparse.size() && sparse[index] != UINT32_MAX && dense[sparse[index]] == e;
    }

    void add(Entity e, T component)
    {
        uint32_t index = entity_index(e);
        if (index < sparse.size() && sparse[index] != UINT32_MAX)
        {
            dense[sparse[index]] = e;
            data[sparse[index]] = component;
            return;
        }
        if (index >= sparse.size())
            sparse.resize(index + 1, UINT32_MAX);
        sparse[index] = data.size();
        dense.push_back(e);
        data.push_back(component);
    }

    T &get(Entity e)
    {
        return data[sparse[entity_index(e)]];
    }

    void remove(Entity e)
    {
        if (!has(e))
            return;
        uint32_t index = entity_index(e);
        uint32_t pos = sparse[index];
        uint32_t last = dense.size() - 1;
        dense[pos] = dense[last];
        data[pos] = data[last];
        // the last entity moved into the hole so repoint its sparse entry
        sparse[entity_index(dense[pos])] = pos;
        dense.pop_back();
        data.pop_back();
        sparse[index] = UINT32_MAX;
    }

    uint32_t size() const
    {
        return data.size();
    }

    Entity entityAt(uint32_t i) const
    {
        return dense[i];
    }

    T &dataAt(uint32_t i)
    {
        return data[i];
    }

  private:
    std::vector<uint32_t> sparse;
    std::vector<Entity> dense;
    std::vector<T> data;
};

class World
{
  public:
    World()
    {
        generation.push_back(0xFF);
    };

    Entity createEntity()
    {
        if (freeList.size() != 0)
        {
            uint32_t index = freeList.back();
            freeList.pop_back();
            return make_entity(index, generation[index]);
        }
        uint32_t index = generation.size();
        generation.push_back(0);
        return make_entity(index, generation[index]);
    };

    void destroyEntity(Entity e)
    {
        if (!alive(e))
            return;
        uint32_t index = entity_index(e);
        generation[index]++;
        freeList.push_back(index);
    };

    bool alive(Entity e) const
    {
        uint32_t index = entity_index(e);
        return index < generation.size() && generation[index] == entity_generation(e);
    }

  private:
    std::vector<uint8_t> generation;
    std::vector<uint32_t> freeList;
};

void moveSystem(Pool<Position> &positions, Pool<Velocity> &velocities, float dt)
{
    for (size_t i = 0; i < velocities.size(); ++i)
    {
        Entity entity = velocities.entityAt(i);
        if (positions.has(entity))
        {
            Position &pos = positions.get(entity);
            Velocity &vel = velocities.dataAt(i);
            pos.x += vel.x * dt;
            pos.y += vel.y * dt;
            pos.z += vel.z * dt;
        }
    }
}

int main()
{
    World world;
    Entity b = world.createEntity();
    Entity c = world.createEntity();

    Pool<Position> positions;
    Pool<Velocity> velocities;
    positions.add(b, {3.0f, 4.0f, 0.0f});
    positions.add(c, {5.0f, 6.0f, 0.0f});
    velocities.add(b, {1.0f, 0.0f, 0.0f});
    velocities.add(c, {0.0f, 2.0f, 0.0f});
    moveSystem(positions, velocities, 0.5f);
    printf("b pos: %.1f %.1f\n", positions.get(b).x, positions.get(b).y);
    printf("c pos: %.1f %.1f\n", positions.get(c).x, positions.get(c).y);

    return 0;
}