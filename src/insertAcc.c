Accident* insertAccident(Accident* tab, Accident* new){
    if (tab==NULL){
        return new;
    }
    else if(tab->accident.collision_id<new->accident.collision_id){
        Accident* tmp = tab;
        tab = new;
        new->next = tmp;
        return tab;
    }
    else {
        tab->next = insertAccident(tab->next, new);
    }
}