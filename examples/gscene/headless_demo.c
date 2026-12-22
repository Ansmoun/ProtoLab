#include "gscene.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static GSCWorld storage;
    GSCWorld* world = &storage;
    GSCNodeDef def;
    GSCNodeId root, child;
    GSCTrackDef track_def;
    GSCKey keys[2];
    GSCTransitionDef transition_def;
    GSCTransitionId transition;
    GSCTransitionSample sample;
    const GSCRRender* render;
    unsigned char snapshot[64 + 256 * 188 + 128 * 280 + 8 * 56];
    size_t snapshot_size;
    memset(&def, 0, sizeof def);
    if (GSC_Init(world, NULL) != GSC_OK) return 1;
    def.name = "root";
    def.parent = GSC_INVALID_NODE;
    def.local = GSC_Transform2D(10.0f, 20.0f, 0.0f, 1.0f);
    def.flags = GSC_NODE_VISIBLE | GSC_NODE_FOCUSABLE;
    def.bounds = (GSCRect){0.0f, 0.0f, 320.0f, 180.0f};
    root = GSC_AddNode(world, &def);
    if (root == GSC_INVALID_NODE) return 2;
    def.name = "child";
    def.parent = root;
    def.local = GSC_Transform2D(15.0f, 0.0f, 0.0f, 1.0f);
    child = GSC_AddNode(world, &def);
    if (child == GSC_INVALID_NODE) return 3;
    memset(&track_def, 0, sizeof track_def);
    memset(keys, 0, sizeof keys);
    track_def.node = child;
    track_def.property = GSC_TRACK_POS_X;
    track_def.keys = keys;
    track_def.key_count = 2;
    track_def.time_scale = 1.0;
    keys[1].time = 1.0;
    keys[1].value[0] = 50.0f;
    if (GSC_AddTrack(world, &track_def) == GSC_INVALID_TRACK) return 4;
    GSC_Tick(world, 0.5, 0.5);
    render = GSC_Render(world, child, 320.0f, 180.0f, 0.5, 0.5);
    if (!render) return 5;
    memset(&transition_def, 0, sizeof transition_def);
    transition_def.old_root = root;
    transition_def.new_root = child;
    transition_def.type = GSC_TRANSITION_FADE;
    transition_def.duration = 1.0;
    transition = GSC_StartTransition(world, &transition_def);
    if (transition == GSC_INVALID_TRANSITION) return 6;
    if (GSC_TransitionSample(world, transition, &sample) != GSC_OK) return 7;
    snapshot_size = GSC_SnapshotSize(world);
    if (snapshot_size > sizeof snapshot || GSC_Snapshot(world, snapshot, snapshot_size) != GSC_OK) return 8;
    printf("gscene demo: nodes=%u st=%.3f at=%.3f render_st=%.3f transition=%.3f snapshot=%zu\n",
           GSC_NodeCount(world), GSC_ShownTime(world), GSC_AnimTime(world),
           render->st, sample.progress, snapshot_size);
    return 0;
}
