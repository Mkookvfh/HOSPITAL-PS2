/* Memory card save/load (slot 1); versions 1-11 migrate into the v12 layout. */
#ifndef SAVE_H
#define SAVE_H

void save_init(void); /* after the MC modules are loaded */
int save_game(int music_on);    /* 1 on success */
int load_game(int *music_on);   /* 1 on success; migrates v1-v7 files to v8 */

#endif
