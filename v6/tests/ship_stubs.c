/* ship_stubs.c — 门层五的最小链接桩：fb.c 引用但本门不驱动
 * 的符号（hints/afford 扫描面——layout/hit 层的依赖边）。桩
 * 只满足链接；门不调用这些路径（门只驱动 px_fb 的像素核心
 * 与 present/poll 面）。零实现——返回空结果的静默桩。 */
#include <stddef.h>

/* px_region_rect：layout.c 的面——空矩形 */
typedef struct { int x, y, w, h; } stub_rect;
const stub_rect k_empty_rect = { 0, 0, 0, 0 };

void *px_region_rect(const void *r)
{
    (void)r;
    return (void *)&k_empty_rect;   /* 只满足链接（不被调用）*/
}

/* px_afford_forms_scan：afford 扫描——零形态 */
int px_afford_forms_scan(void *g, void *report, void *user)
{
    (void)g; (void)report; (void)user;
    return 0;
}
