/* Memory card save/load (slot 1); legacy versions migrate to v6. */
#ifndef SAVE_H
#define SAVE_H

void save_init(void); /* after the MC modules are loaded */
int save_game(int music_on);    /* 1 on success */
int load_game(int *music_on);   /* 1 on success; migrates v1-v5 files to v6 */

#endif
