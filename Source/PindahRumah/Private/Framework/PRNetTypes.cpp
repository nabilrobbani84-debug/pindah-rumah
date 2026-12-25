#include "Framework/PRNetTypes.h"

bool FPRNetSnapshot::NetSerialize(FArchive& Ar, UPackageMap*, bool& bOutSuccess)
{
    uint32 Count = static_cast<uint32>(FMath::Min(Bytes.Num(), MaxBytes));
    Ar << MatchId;
    Ar.SerializeInt(Count, MaxBytes + 1);
    if (Ar.IsLoading())
    {
        if (Ar.IsError() || Count > static_cast<uint32>(MaxBytes)) { bOutSuccess = false; return true; }
        Bytes.SetNumUninitialized(static_cast<int32>(Count));
    }
    if (Count > 0) { Ar.Serialize(Bytes.GetData(), Count); }
    bOutSuccess = !Ar.IsError();
    return true;
}
