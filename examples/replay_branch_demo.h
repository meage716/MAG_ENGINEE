// Ders 29: arac katmaninda, Game/Start disinda ve SaveBusy()==false iken.
static bool ReplayLesson(void) {
    if(!ReplayRename("Referans")) return false;
    if(!ReplayProtect(true)) return false;
    int dal=ReplayBranch("Mektubu teslim et");
    if(dal<0) return false;
    return ReplayReason("Mektup teslim secenegi denenecek");
}
