#include "MyTrackInfo.hh"

MyTrackInfo::MyTrackInfo()
: G4VUserTrackInformation(), fVertexVolumeName("undefined")
{
}

MyTrackInfo::~MyTrackInfo()
{
}

void MyTrackInfo::SetVertexVolumeName(const G4String& volName) {
    fVertexVolumeName = volName;
}

G4String MyTrackInfo::GetVertexVolumeName() const {
    return fVertexVolumeName;
}
