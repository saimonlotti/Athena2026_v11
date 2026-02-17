#ifndef MYTRACKINFO_HH
#define MYTRACKINFO_HH

#include "G4VUserTrackInformation.hh"
#include "G4String.hh"

class MyTrackInfo : public G4VUserTrackInformation {
public:
    MyTrackInfo();
    virtual ~MyTrackInfo();

    void SetVertexVolumeName(const G4String& volName);
    G4String GetVertexVolumeName() const;

private:
    G4String fVertexVolumeName;
};

#endif // MYTRACKINFO_HH
