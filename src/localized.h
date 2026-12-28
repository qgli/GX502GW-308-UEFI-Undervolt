/* Policy stays in saved.h and limits.h. Translate field names only.
 * Numeric strings, units and register abbreviations are never re-parsed. */
_Static_assert(COUNT(fieldnames)==3*COUNT(fields),"check lock translations");
_Static_assert(COUNT(terms)==3*COUNT(tokens),"check diagnostic translations");
static void diagnostic_text(unsigned x,unsigned y,const char *s){
    while(*s && x<1760){
        if(*s==' '){
            unsigned n=0;
            while(*s==' '){n++;s++;}
            x+=n>1?32:12;
            continue;
        }
        unsigned i=0;
        for(;i<COUNT(tokens);i++){
            const char *k=tokens[i];unsigned j=0;
            while(k[j] && s[j]==k[j])j++;
            if(k[j] || (s[j] && s[j]!=' '))continue;
            const Layer *p=terms[language*COUNT(tokens)+i];
            layer_at(p,x,y);x+=p->w;s+=j;
            break;
        }
        if(i==COUNT(tokens)){
            unsigned c=(unsigned char)*s++;
            layer_at(alphabet[c>=32&&c<=126?c-32:31],x,y);
            x+=17;
        }
    }
}
static void draw_locks(void){
    for(unsigned j=0;j<COUNT(fields);j++){
        layer(fieldnames[language*COUNT(fields)+j]);
        unsigned v=fields[j].value;
        diagnostic_text(756+800*(j%2),371+54*(j/2),v==0?"OFF":v==1?"ON":"?");
    }
}
static int setup_notice(void){
    if(!visual())return 0;
    layer(bios_page[language]);return flush_ui();
}
