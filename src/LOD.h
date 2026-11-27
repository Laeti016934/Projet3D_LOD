#pragma once

#include "objectinstance.h"
class LOD
{

public:


    enum LODType
    {
        NoCrossFade = 0,
        CrossFade = 1,
        // Optionel: Nainite = 2
    };


    LOD(ObjectInstance obj, LODType type = NoCrossFade);
    ~LOD();

    // uuuh idk

    void draw();

private:

    // what am I doing even doing...
    LODType m_LODType;

};
