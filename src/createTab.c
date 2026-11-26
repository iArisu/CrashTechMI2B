Accident* createTab(FILE* f){
    if (file==NULL){
        exit(44);
    }
    Accident tab[SIZE] = malloc(SIZE*sizeof(Accident));
    if(tab==NULL){
        exit(47);
    }
    for(int i = 0; i<SIZE; i++){
        tab[i]=NULL;
    }
    while(){
        Accident* new = malloc(sizeof(Accident));
        if(new == NULL){
            exit(49);
        }
        new->next = NULL;
        ...
        int index = new->accident.year-2005;
        tab[index] = insertAccident(tab[index], new);
    }
    return tab;
}