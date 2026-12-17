#ifndef I_MESH_LOADER_H
#define I_MESH_LOADER_H

#include <string>


class Mesh;
class PathManager;

class IMeshFormatLoader
{

    public:

        virtual bool Load(const std::string file, Mesh *mesh) = 0;

        virtual void  SetPathManager(PathManager* manager) {}

        virtual void Deallocate() {}
};

#endif