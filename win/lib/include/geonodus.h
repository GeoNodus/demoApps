#ifndef GEONODUS_H
#define GEONODUS_H

#include "geonodus_API.h"

// Not in HAPI: library version — major, minor and build number. Needs no session. Any pointer may be nullptr
GN_DECL gnGetVersion(unsigned int* major_ver, unsigned int* minor_ver, unsigned int* build_number);

GN_DECL gnCreateSession(GN_SessionId* sessionID);
GN_DECL gnCloseSession(GN_SessionId sessionID);

GN_DECL gnGetTimelineOptions(const GN_SessionId, GN_TimelineOptions* timeline_options);
GN_DECL gnSetTimelineOptions(const GN_SessionId, const GN_TimelineOptions* timeline_options);
GN_DECL gnGetTime(const GN_SessionId, double* time);
GN_DECL gnSetTime(const GN_SessionId, double time);

GN_DECL gnCreateNode(const GN_SessionId, GN_NodeId parent, const char* operat, const char* lbl, GN_Bool withCook,
    GN_NodeId* res);

GN_DECL gnDeleteNode(const GN_SessionId, GN_NodeId node_id);

GN_DECL gnRenameNode(const GN_SessionId, GN_NodeId node_id, const char* new_name);

// HAPI_ConnectNodeInput: connects input input_ind of node_id to output output_ind of node_to_conn. If the input is
// already connected, the previous connection is replaced (as in Houdini); connecting the same node and output again
// succeeds without changes. A connection that would create a cycle or join nodes of different networks fails and
// leaves the previous connection as it was.
GN_DECL gnConnectNodeInput(const GN_SessionId, GN_NodeId node_id, int input_ind, GN_NodeId node_to_conn,
    int output_ind);

GN_DECL gnDisconnectNodeInput(const GN_SessionId, GN_NodeId node_id, int input_ind);

// Whether the node is dirty (HDK: the node's isDirty)
GN_DECL gnIsNodeDirty(const GN_SessionId, GN_NodeId node_id, GN_Bool* is_dirty);

GN_DECL_RETURN(GN_CookOptions) gnCookOptions_Create();

// HDK model: a non-blocking call. The cook is queued in the session's cook queue and runs on its job thread. Track the
// result by the node's cook state (see gnGetCookState / gnWaitCook).
GN_DECL gnCookNode(const GN_SessionId, GN_NodeId node_id, const GN_CookOptions* cook_options);

// The node's cook state (like HAPI_Node_GetCookStatus)
GN_DECL gnGetCookState(const GN_SessionId, GN_NodeId node_id, GN_CookState* cook_state);

// Waits until the node's cook finishes (as in HDK: waits for the cooking flag to clear).
// timeout_ms < 0 — wait until done (no limit).
// GN_RESULT_SUCCESS — the cook finished; GN_RESULT_USER_INTERRUPTED — timeout (the cook is still running).
GN_DECL gnWaitCook(const GN_SessionId, GN_NodeId node_id, GN_Int64 timeout_ms);

// Session status (HAPI-style): GN_STATUS_COOK_STATE returns a GN_State.
// A client can wait for the cook to finish with:
//   while (status == GN_STATE_COOKING) { gnGetStatus(...); }
GN_DECL gnGetStatus(const GN_SessionId, GN_StatusType status_type, int* status);

// Session status string. As in HAPI: call *BufLength() first, then *String().
// *BufLength() caches the string, so the length and the contents match between the two calls.
GN_DECL gnGetStatusStringBufLength(const GN_SessionId, GN_StatusType status_type, GN_StatusVerbosity verbosity,
    int* buffer_length);

GN_DECL gnGetStatusString(const GN_SessionId, GN_StatusType status_type, char* string_value, int length);

// Errors and warnings of the node's last cook (HAPI_ComposeNodeCookResult / HAPI_GetComposedNodeCookResult): one
// message per line, "Error: ..." / "Warning: ..." (GN_STATUSVERBOSITY_ERRORS — only errors). For Attribute Wrangle
// the VEX compile errors carry the line and column: "Error: (2,5) Syntax error, unexpected ...". An empty string —
// no messages. As in HAPI: call gnComposeNodeCookResult() first, then gnGetComposedNodeCookResult() (the composed
// string is kept until the next compose call).
GN_DECL gnComposeNodeCookResult(const GN_SessionId, GN_NodeId node_id, GN_StatusVerbosity verbosity,
    int* buffer_length);
GN_DECL gnGetComposedNodeCookResult(const GN_SessionId, char* string_value, int length);

// Not in HAPI: the session console (an Output window of a client). The session keeps a log of messages: each line
// written by printf / print of VEX (GN_CONSOLE_MESSAGE; at most 1000 printf calls per cook of a node, the rest are
// counted in one warning) and the errors and warnings of every node cook (the same texts as
// gnComposeNodeCookResult). There are no callbacks, as in HAPI: the client polls. It remembers the id of the last
// message it has read (0 at first) and asks for the newer ones:
//   int count = 0;
//   gnGetConsoleMessageCount(session, last_id, &count);
//   gnGetConsoleMessages(session, last_id, messages, 0, count);   // ordered by id
//   gnGetConsoleMessageText(session, messages[i].id, buffer, messages[i].textLength);
//   last_id = messages[count - 1].id;
// The log is bounded (10000 messages, 4 MB of text): the oldest messages are evicted. With the environment variable
// GEONODUS_CONSOLE_STDOUT=1 every message is also printed to stdout ("Error: ..." / "Warning: ..." prefixes).
// The number of messages with an id greater than after_id
GN_DECL gnGetConsoleMessageCount(const GN_SessionId, int after_id, int* count);
// The messages with an id greater than after_id, from the start-th of them (0-based), length of them. start + length
// must not exceed the count, otherwise GN_RESULT_INVALID_ARGUMENT
GN_DECL gnGetConsoleMessages(const GN_SessionId, int after_id, GN_ConsoleMessage* messages, int start, int length);
// The text of a message (truncated to length - 1 bytes). GN_RESULT_INVALID_ARGUMENT — no such message (evicted or
// cleared)
GN_DECL gnGetConsoleMessageText(const GN_SessionId, int message_id, char* string_value, int length);
// Removes all messages; ids continue from where they were
GN_DECL gnClearConsole(const GN_SessionId);

// Not in HAPI: library memory diagnostics (MemoryTracker over scalable_malloc). allocated_total — bytes allocated
// since the library was loaded (only grows: its increase over a cook shows whether the cook allocated memory), in_use —
// bytes in use now. Either pointer may be nullptr
GN_DECL gnGetMemoryStats(GN_Int64* allocated_total, GN_Int64* in_use);

// Not in HAPI: adds a folder (UTF-8 path) to the font search path of the Font SOP, for the whole process (like
// HOUDINI_FONT_PATH). The library already searches the standard font folders of the OS and the folders listed in the
// GEONODUS_FONT_PATH environment variable; an application adds the folders it knows (a Qt application —
// QStandardPaths::FontsLocation). Folders are searched recursively; the font menu of Font nodes created afterwards
// includes the new fonts
GN_DECL gnAddFontSearchPath(const char* directory);

GN_DECL gnGetStringBufLength(const GN_SessionId, GN_StringHandle string_handle, int* buffer_length);

GN_DECL gnGetString(const GN_SessionId, GN_StringHandle string_handle, char* string_value, int length);

GN_DECL gnGetNodePath(const GN_SessionId, GN_NodeId node_id, GN_NodeId relative_to_node_id, GN_StringHandle* path);

GN_DECL gnGetNodeInfo(const GN_SessionId, GN_NodeId node_id, GN_NodeInfo* node_info);

// HAPI_GetNodeInputName / HAPI_GetNodeOutputName: the label of a node input / output — the tooltip of a pin in the
// network editor (hou.Node.inputLabels / outputLabels), e.g. "Geometry to Copy" and "Target Points to Copy to" of
// Copy to Points; an input without a label of its own is "Input N", an output — "Output N" (N from 1), as in Houdini.
// The labels of a SOP subnet inputs are its label1..label4 parameters. Unlike Houdini 21, whose HAPI returns empty
// strings for built-in (non-HDA) operators, the label is always given. input_idx — 0 .. GN_NodeInfo::inputCount - 1,
// output_idx — 0 .. GN_NodeInfo::outputCount - 1 (otherwise GN_RESULT_INVALID_ARGUMENT). The string handle is valid
// until the next call of the same function for the same node and index.
GN_DECL gnGetNodeInputName(const GN_SessionId, GN_NodeId node_id, int input_idx, GN_StringHandle* name);
GN_DECL gnGetNodeOutputName(const GN_SessionId, GN_NodeId node_id, int output_idx, GN_StringHandle* name);

// HAPI_IsNodeValid: whether the node still exists. As in Houdini, a node id stays the same while the node is alive
// (deleting other nodes does not change it), and the id of a deleted node is never given to a new one.
// unique_node_id — GN_NodeInfo::uniqueNodeId. Always GN_RESULT_SUCCESS (except an invalid session / answer == NULL),
// the answer is in *answer.
GN_DECL gnIsNodeValid(const GN_SessionId, GN_NodeId node_id, int unique_node_id, GN_Bool* answer);

GN_DECL gnComposeChildNodeList(const GN_SessionId, GN_NodeId parent, GN_NodeTypeBits type_filter,
    GN_NodeFlagsBits flags_filter, GN_Bool recursive, int* count);

// The node's Display flag (HAPI_SetNodeDisplay). For a SOP it selects which node of the network is output (to the
// viewport and as the object's geometry): the flag is exclusive among the SOPs of a network, turning it on for one node
// turns it off for the others; it cannot be turned off on a SOP (the call changes nothing) — only turned on for another
// node. The first SOP of a network gets Display and Render itself; when the node with the flag is deleted, the flag
// moves to its input (or to the last SOP of the network). For an object (a network on /obj) it is visibility, on at
// creation; objects have no Render flag. To read the flags use the GN_NODEFLAGS_DISPLAY / GN_NODEFLAGS_RENDER filter of
// gnComposeChildNodeList, GN_GeoInfo::isDisplayGeo, gnGetDisplayGeoInfo.
GN_DECL gnSetNodeDisplay(const GN_SessionId, GN_NodeId node_id, int onOff);

GN_DECL gnGetComposedChildNodeList(const GN_SessionId, GN_NodeId parent, GN_NodeId* child_array, int count);

GN_DECL gnGetGeoInfo(const GN_SessionId, GN_NodeId node_id, GN_GeoInfo* geo_info);

// HAPI_GetDisplayGeoInfo: the geometry of the object's (network's) Display SOP. For a SOP with the Display flag — its own;
// for a SOP without it and a network without SOPs — an error (GN_RESULT_FAILURE). Read the geometry by
// geo_info->nodeId.
GN_DECL gnGetDisplayGeoInfo(const GN_SessionId, GN_NodeId object_node_id, GN_GeoInfo* geo_info);

GN_DECL gnGetPartInfo(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, GN_PartInfo* part_info);

// Local bbox of the Detail over all point positions "P". As in HDK/GU_Detail, it is recomputed on every request,
// without a cache.
GN_DECL gnGetDetailBoundingBox(const GN_SessionId, GN_NodeId node_id, GN_BoundingBox* bbox);

// HAPI_GetObjectTransform: the transform of an object (geo, null on /obj). As in HAPI, SOP geometry is read in the space
// of its object, and this matrix takes it to world space. relative_to_node_id: -1 or /obj (0) — world (this is how HAPI
// behaves in Houdini 21, although its documentation calls it the local transform), another object — relative to it
// (world(node) * world(relative)^-1; relative to the parent on input 0 — local, the object itself — identity). Not an
// object — GN_RESULT_INVALID_ARGUMENT. The decomposition is exact, shear included
GN_DECL gnGetObjectTransform(const GN_SessionId, GN_NodeId node_id, GN_NodeId relative_to_node_id,
    GN_RSTOrder rst_order, GN_Transform* transform);

// HAPI_ConvertTransformQuatToMatrix: a 4x4 matrix of 16 floats in rows, row vectors (p' = p * M, translation —
// matrix[12..14]; the same layout is an OpenGL column-major matrix). Unlike HAPI, shear is applied (HAPI in
// Houdini 21 uses it as a pivot)
GN_DECL gnConvertTransformQuatToMatrix(const GN_SessionId, const GN_Transform* transform, float* matrix);

// HAPI_ConvertMatrixToQuat: decomposes a matrix (layout as in gnConvertTransformQuatToMatrix) in the given order
GN_DECL gnConvertMatrixToQuat(const GN_SessionId, const float* matrix, GN_RSTOrder rst_order,
    GN_Transform* transform_out);

GN_DECL gnGetAttributeInfo(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    GN_AttributeOwner owner, GN_AttributeInfo* attr_info);

// Attribute data of a part (HAPI_GetAttribute*Data). attr_info is an input, as in HAPI: the owner is taken from it
// (usually the struct from gnGetAttributeInfo); stride — the step between tuples in data_array, -1 — tupleSize.
// Numeric attributes are read by any of the numeric functions with type conversion; string attributes — only by
// gnGetAttributeStringData (handles of the session's StringTable, valid while the node's geometry is alive).
GN_DECL gnGetAttributeFloatData(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    GN_AttributeInfo* attr_info, int stride, float* data_array, int start, int length);

GN_DECL gnGetAttributeFloat64Data(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    GN_AttributeInfo* attr_info, int stride, double* data_array, int start, int length);

GN_DECL gnGetAttributeIntData(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    GN_AttributeInfo* attr_info, int stride, int* data_array, int start, int length);

GN_DECL gnGetAttributeInt64Data(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    GN_AttributeInfo* attr_info, int stride, GN_Int64* data_array, int start, int length);

// HAPI_GetAttributeStringData: tupleSize handles per element, no stride
GN_DECL gnGetAttributeStringData(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    GN_AttributeInfo* attr_info, GN_StringHandle* data_array, int start, int length);

GN_DECL gnGetVertexList(const GN_SessionId, GN_NodeId node, GN_PartId part, int* vertex_array, int start, int length);

GN_DECL gnGetFaceCounts(const GN_SessionId, GN_NodeId node, GN_PartId part, int* counts_array, int start, int length);

GN_DECL gnGetCurveCounts(const GN_SessionId, GN_NodeId node, GN_PartId part, int* counts_array, int start, int length);

GN_DECL gnGetCurveInfo(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_CurveInfo* info);

GN_DECL gnGetCurveOrders(const GN_SessionId, GN_NodeId node, GN_PartId part, int* orders_array, int start, int length);

// HAPI_GetCurveKnots: the knots of the part's curves one after another, GN_CurveInfo::knotCount of them (order + the
// number of CVs per curve); start and length are knot indices. NURBS and Bezier curves are unrolled B-splines: closed
// ones repeat their first CVs at the end, the curve is evaluated on [knots[order − 1], knots[number of CVs]]
GN_DECL gnGetCurveKnots(const GN_SessionId, GN_NodeId node, GN_PartId part, float* knots_array, int start, int length);

// Volumes (HAPI: Volumes group). A volume part (GN_PARTTYPE_VOLUME) is one volume primitive; the part has one point
// (the volume's position), one face and one vertex, and its attributes are those of that primitive.

// HAPI_GetVolumeInfo: name, index bounding box of the active voxels, value type and the transform (see GN_VolumeInfo)
GN_DECL gnGetVolumeInfo(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_VolumeInfo* volume_info);

// HAPI_GetFirstVolumeTile / HAPI_GetNextVolumeTile: iterate over the 8x8x8 tiles that hold voxel data (as HAPI with
// VDB — leaf nodes), in the order of the VDB tree. Constant regions (the deep inside of an SDF, the inside of a fog
// volume) are not iterated: read them with gnGetVolumeTileFloatData of any tile of the bounding box. After the last
// tile, isValid is false. gnGetNextVolumeTile takes the current tile and replaces it with the next one
GN_DECL gnGetFirstVolumeTile(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_VolumeTileInfo* tile);
GN_DECL gnGetNextVolumeTile(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_VolumeTileInfo* tile);

// HAPI_GetVolumeTileFloatData: the values of an 8x8x8 tile, x fastest (index x + 8 * y + 64 * z), tupleSize floats per
// voxel; length — 512 * tupleSize. The tile can be any 8-aligned tile: voxels outside the index bounding box get
// fill_value, voxels inside it — the volume's value (the background where nothing is stored)
GN_DECL gnGetVolumeTileFloatData(const GN_SessionId, GN_NodeId node, GN_PartId part, float fill_value,
    const GN_VolumeTileInfo* tile, float* values_array, int length);

// HAPI_GetVolumeVoxelFloatData: the value of one voxel (value_count = tupleSize)
GN_DECL gnGetVolumeVoxelFloatData(const GN_SessionId, GN_NodeId node, GN_PartId part, int x_index, int y_index,
    int z_index, float* values_array, int value_count);

// HAPI_GetVolumeBounds: the bounding box of the active voxels (their outer faces) in the space of the object, and its
// center; any pointer can be null
GN_DECL gnGetVolumeBounds(const GN_SessionId, GN_NodeId node, GN_PartId part, float* x_min, float* y_min, float* z_min,
    float* x_max, float* y_max, float* z_max, float* x_center, float* y_center, float* z_center);

// HAPI_GetVolumeVisualInfo: SDF — GN_VOLUMEVISTYPE_ISO (iso 0), other volumes — GN_VOLUMEVISTYPE_SMOKE; density 1
GN_DECL gnGetVolumeVisualInfo(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_VolumeVisualInfo* visual_info);

// Not in HAPI: the grid class of the volume (SDF, fog or other)
GN_DECL gnGetVolumeClass(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_VolumeClass* volume_class);

// Node parameters (HDK: ParmList/NodeParms, declared by the node through a Template in its constructor).
// start — for gnGetParameters the parameter index; for gnGetParm*Values the index in the HAPI-style flat array of
// values of that type (GN_ParmInfo::*ValuesIndex).

GN_DECL gnGetParameters(const GN_SessionId, GN_NodeId node, GN_ParmInfo* parm_infos_array, int start, int length);

GN_DECL gnGetParmIntValues(const GN_SessionId, GN_NodeId node, int* values_array, int start, int length);

GN_DECL gnSetParmIntValues(const GN_SessionId, GN_NodeId node, const int* values_array, int start, int length);

GN_DECL gnGetParmFloatValues(const GN_SessionId, GN_NodeId node, float* values_array, int start, int length);

GN_DECL gnSetParmFloatValues(const GN_SessionId, GN_NodeId node, const float* values_array, int start, int length);

GN_DECL gnParmHasExpression(const GN_SessionId, GN_NodeId node, const char* parm_name, int ind, GN_Bool* has_expr);

GN_DECL gnGetParmExpression(const GN_SessionId, GN_NodeId node, const char* parm_name, int ind, GN_StringHandle* value);

GN_DECL gnRemoveParmExpression(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int index);

GN_DECL gnSetParmExpression(const GN_SessionId, GN_NodeId node, const char* value, GN_ParmId parm_id, int index);

GN_DECL gnGetParmChoiceLists(const GN_SessionId, GN_NodeId node, GN_ParmChoiceInfo* parm_choices_array, int start,
    int length);

// --- Animation: keyframes (HAPI_SetAnimCurve / HAPI_SetTransformAnimCurve; the rest is not in HAPI — HDK: CH_Key,
// hou.Parm.setKeyframe / keyframes / deleteKeyframeAtFrame) -----------------------------------------------------------
// A component of a numeric parameter (int, float, toggle, menu; not a string, a multiparm count or a button) can be
// animated (a multiparm count takes an expression only, see gnInsertMultiparmInstance). parm_index — the component. A keyed component is time dependent: gnSetTime dirties it. An int component
// rounds the value of its keys (floor(v + 0.5), as in Houdini). gnSetParmIntValues / gnSetParmFloatValues on a keyed
// component set a key at the current time (as hou.Parm.set): the key there gets the value, without a key a new
// bezier() key with auto slopes is added; the current value is no change. gnSetParmExpression replaces the keys with
// the expression; gnRemoveParmExpression removes keys too (Delete Channel: the current value stays); a keyed
// component has no expression (gnParmHasExpression gives false). The keys are saved in graphs and assets.

// HAPI_SetAnimCurve: merges the keys into the curve of the component (as HAPI does: existing keys stay, a key at the
// same time is replaced; keyframe_count 0 changes nothing). The keys get bezier() with zero acceleration and the
// given slopes.
GN_DECL gnSetAnimCurve(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index,
    const GN_Keyframe* curve_keyframes_array, int keyframe_count);

// HAPI_SetTransformAnimCurve: gnSetAnimCurve on the t / r / s component of an object; rotations get qlinear() (as
// HAPI does). GN_TRANSFORM_QX..QW — GN_RESULT_INVALID_ARGUMENT (an object has no quaternion parameters).
GN_DECL gnSetTransformAnimCurve(const GN_SessionId, GN_NodeId node, GN_TransformComponent trans_comp,
    const GN_Keyframe* curve_keyframes_array, int keyframe_count);

GN_DECL_RETURN(GN_KeyframeEx) gnKeyframeEx_Create();

// The number of keys of the component (0 — not animated, an expression is not keys)
GN_DECL gnGetAnimCurveKeyCount(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index,
    int* key_count);

// The keys of the component in time order, from start (as stored: auto slopes are already computed)
GN_DECL gnGetAnimCurve(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index,
    GN_KeyframeEx* keyframes_array, int start, int length);

// Values of the component at the given times (seconds) without changing the session time: keys are evaluated
// exactly, an expression at the current time, a static value as is (for drawing curves, e.g. an animation editor)
GN_DECL gnGetAnimCurveValues(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index,
    const double* times_array, double* values_array, int count);

// Replaces the whole curve of the component (an expression too) with the keys as given: sorted by time, of keys at
// one time the last one stays, auto slopes are not recomputed. keyframe_count 0 removes the animation, the current
// value stays.
GN_DECL gnSetAnimCurveEx(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index,
    const GN_KeyframeEx* keyframes_array, int keyframe_count);

// Adds a key or replaces the key at the same time (hou.Parm.setKeyframe); auto slopes of the key and its neighbours
// are recomputed.
GN_DECL gnSetKeyframe(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index,
    const GN_KeyframeEx* keyframe);

// Alt+click on a parameter in Houdini: a bezier() key with auto slopes at time with the value of the component at
// that time; an existing key at that time stays as it is. parm_index -1 — every component of the parameter.
GN_DECL gnAddKeyframe(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index, double time);

// Removes the key at time (within 1e-6 s); removing the last key removes the animation, the value stays.
// GN_RESULT_INVALID_ARGUMENT — no key there.
GN_DECL gnRemoveKeyframe(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int parm_index, double time);

// Parameter tags (HAPI_GetParmTagName / HAPI_GetParmTagValue / HAPI_ParmHasTag), GN_ParmInfo::tagCount of them. A
// code string has editor = "1", editorlang = "VEX", editorlines = "8-30" (Attribute Wrangle: snippet), as in Houdini.
GN_DECL gnGetParmTagName(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int tag_index,
    GN_StringHandle* tag_name);
GN_DECL gnGetParmTagValue(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, const char* tag_name,
    GN_StringHandle* tag_value);
GN_DECL gnParmHasTag(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, const char* tag_name, GN_Bool* has_tag);

GN_DECL gnGetParmStringValues(const GN_SessionId, GN_NodeId node, GN_Bool evaluate, GN_StringHandle* vals_array,
    int start, int length);

GN_DECL gnSetParmStringValue(const GN_SessionId, GN_NodeId node, const char* value, GN_ParmId parm_id, int index);

// Multiparm instances (HAPI_InsertMultiparmInstance / HAPI_RemoveMultiparmInstance): parm_id — a
// GN_PARMTYPE_MULTIPARMLIST parameter, instance_position — the instance number starting at
// GN_ParmInfo::instanceStartOffset (usually 1, 0 for the Add SOP); inserting at instanceStartOffset + count appends.
// The number of instances can also be set by writing the multiparm's int value (gnSetParmIntValues).
// Instance parameters after the insert/remove position are renumbered, the ids of the parameters after them shift.
// Linked multiparm (a ramp referencing another ramp; Paste Relative References on a ramp): gnSetParmExpression on the
// multiparm count (component 0) makes the number of instances follow the expression. If the expression is exactly
// ch("path") to another multiparm, every instance component also gets ch() to the instance at the same place of that
// multiparm (pos -> pos, value -> value, interp -> interp; a scalar goes to every component), and instances created
// later as the count follows get these references too, so the ramp follows the source entirely. Inserting or removing
// an instance, or writing another count, removes the count expression (the instance references stay).
GN_DECL gnInsertMultiparmInstance(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int instance_position);
GN_DECL gnRemoveMultiparmInstance(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, int instance_position);

// Not in HAPI: user (spare) parameters of a node (HDK: OP_Node::addSpareParms; hou.Node.addSpareParmTuple,
// removeSpareParmTuple, removeSpareParms). Every node has them except the /obj root and SOP subnet input nodes; they do
// not affect the node's cook, expressions read their values: ch("/obj/geo1/null1/amp") in other nodes works as with
// node parameters. GN_ParmInfo::spare marks such a parameter. Errors — GN_RESULT_INVALID_ARGUMENT, the text is in the
// GN_STATUS_CALL_RESULT status string.
//
// gnAddSpareParm: a parameter from a template — the last child of parent_id (-1 — the root, otherwise a
// GN_PARMTYPE_FOLDER, except the folders of multiparm instances; the node's own folders are allowed too). A tab folder
// joins the tab set if that set comes last (for an object — next to Transform), otherwise it gets its own set.
// *parm_id — the id of the new parameter (for a folder — the folder's id, its set is parentId). The ids of the
// parameters after the insert position shift; values, expressions and references to them stay. The node does not get
// dirty. ch() references to a not yet existing parameter with this path get resolved.
GN_DECL gnAddSpareParm(const GN_SessionId, GN_NodeId node, const GN_SpareParmTemplate* parm_template,
    GN_ParmId parent_id, GN_ParmId* parm_id);
// Removes a user parameter (a folder — with its contents; a set — with all its folders; a set left without folders is
// removed too). Node parameters cannot be removed (GN_RESULT_INVALID_ARGUMENT). The removed parameter's expressions are
// dropped; ch() to it in other parameters becomes unresolved — gives 0, and those parameters (and their nodes) get
// dirty; if a parameter with the same path is created later, the references resolve again. The ids of the parameters
// after the removed one shift
GN_DECL gnRemoveSpareParm(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id);
// All user parameters of the node (hou.Node.removeSpareParms)
GN_DECL gnRemoveSpareParms(const GN_SessionId, GN_NodeId node);
// A new name for a user parameter (as editing the name in Houdini's Edit Parameter Interface): the position, values and
// expressions stay with it, and ch() references to it in the expressions of any node (the node itself included) are
// rewritten to the new name — ch("../ctrl/amp") → ch("../ctrl/gain"), ch("../ctrl/ampx") → ch("../ctrl/gainx"); a
// folder with its own set renames the set too ("<name>_folders"). The name is checked as in gnAddSpareParm; a node
// parameter and a folder set cannot be renamed (GN_RESULT_INVALID_ARGUMENT). Parameter ids do not change
GN_DECL gnRenameSpareParm(const GN_SessionId, GN_NodeId node, GN_ParmId parm_id, const char* new_name);

GN_DECL gnGetAttributeNames(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_AttributeOwner owner,
    GN_StringHandle* attr_names, int count);

// Groups (as HAPI_GetGroupNames / HAPI_GetGroupMembership / HAPI_GetEdgeCountOfEdgeGroup). The number of groups of each
// type is in GN_GeoInfo (pointGroupCount, primitiveGroupCount, edgeGroupCount); internal groups are hidden. Names are in
// group creation order.
GN_DECL gnGetGroupNames(const GN_SessionId, GN_NodeId node, GN_GroupType group_type,
    GN_StringHandle* group_names_array, int group_count);

// Group membership of the part's elements: 1 — the element is in the group, 0 — it is not. For points and primitives —
// in the part's element order (a piece of a split face — as its primitive; points of a curve part — as the detail
// points they repeat), the length is GN_PartInfo::pointCount / faceCount. For edges — pairs of the part's point indices
// (2 numbers per edge, gnGetEdgeCountOfEdgeGroup edges) in group order; an edge whose points are not in the part is
// skipped. membership_array_all_equal (optional, not used for edges) — all elements of the part are equally in or out
// of the group.
GN_DECL gnGetGroupMembership(const GN_SessionId, GN_NodeId node, GN_PartId part, GN_GroupType group_type,
    const char* group_name, GN_Bool* membership_array_all_equal, int* membership_array, int start, int length);

// The number of edges of the group with both points in the part
GN_DECL gnGetEdgeCountOfEdgeGroup(const GN_SessionId, GN_NodeId node, GN_PartId part, const char* group_name,
    int* edge_count);

// --- Input geometry (HAPI_CreateInputNode and the HAPI geometry setters) ---------------------------------------------
// Geometry given by the caller: points, vertices, faces or curves, attributes and groups. The setters describe one part
// (a mesh or curves) of a SOP; gnCommitGeo builds the geometry and locks the SOP with it (as a hard-locked node in
// Houdini): the node no longer cooks its operator or its inputs, it outputs the committed geometry, and the nodes
// connected to it cook with it. The graph (gnSaveGraph) stores the geometry of locked nodes ("geometry" of the node,
// the format is in geometry/geo_json.h of the library), so such a graph opens in any client. The description stays
// after the commit, as in HAPI: committing again gives the same geometry, and setting one attribute (an animated P)
// and committing again changes only it. part_id is not used (one part): pass 0. Errors — GN_RESULT_INVALID_ARGUMENT
// (GN_RESULT_NODE_INVALID — no such node), the text is in the GN_STATUS_CALL_RESULT status string.
//
// A typical mesh:
//   gnCreateInputNode(s, -1, &node, "mesh");             // /obj/input_mesh/input_mesh
//   GN_PartInfo part = {0}; part.type = GN_PARTTYPE_MESH;
//   part.pointCount = 4; part.vertexCount = 6; part.faceCount = 2;
//   gnSetPartInfo(s, node, 0, &part);
//   GN_AttributeInfo p = {0}; p.exists = 1; p.owner = GN_ATTROWNER_POINT; p.storage = GN_STORAGETYPE_FLOAT;
//   p.count = 4; p.tupleSize = 3; p.typeInfo = HAPI_ATTRIBUTE_TYPE_POINT;
//   gnAddAttribute(s, node, 0, "P", &p);
//   gnSetAttributeFloatData(s, node, 0, "P", &p, positions, 0, 4);
//   gnSetVertexList(s, node, 0, vertices, 0, 6);         // the point of each vertex, face after face
//   gnSetFaceCounts(s, node, 0, faceCounts, 0, 2);       // vertices per face
//   gnCommitGeo(s, node);

// HAPI_CreateInputNode: a Null SOP for input geometry, named "input_<name>" (without a name "input_"; a taken name gets
// a number). parent_node_id — a geo object or a SOP subnet to create it in, -1 — a new geo object on /obj with the same
// name. GN_GeoInfo::type of the node is GN_GEOTYPE_INPUT. The geometry can also be set on any other SOP (except a SOP
// subnet), as in HAPI
GN_DECL gnCreateInputNode(const GN_SessionId, GN_NodeId parent_node_id, GN_NodeId* node_id, const char* name);

// HAPI_SetPartInfo: the part type (GN_PARTTYPE_MESH or GN_PARTTYPE_CURVE) and its counts — pointCount, vertexCount and
// faceCount (faces of a mesh, curves of a curve part); attributeCounts are not used. Starts a new description: the
// attributes, groups, vertex list and counts set before are dropped (the committed geometry stays until the next
// commit). P always exists (points at the origin until it is set)
GN_DECL gnSetPartInfo(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const GN_PartInfo* part_info);

// HAPI_SetFaceCounts: the number of vertices of each face (at least 1), start and length — face indices
GN_DECL gnSetFaceCounts(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const int* face_counts_array,
    int start, int length);

// HAPI_SetVertexList: the point of each vertex (faces one after another, in the order of their vertices). A curve
// part may go without it: vertex i is then point i
GN_DECL gnSetVertexList(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const int* vertex_list_array,
    int start, int length);

// HAPI_AddAttribute: an attribute of attr_info->owner with attr_info->storage (INT, INT64, FLOAT, FLOAT64, STRING;
// UINT8 / INT8 / INT16 are stored as INT; arrays and dictionaries are not supported), attr_info->tupleSize components
// and attr_info->typeInfo (HAPI_ATTRIBUTE_TYPE_INVALID — guessed from the name: N — normal, Cd — color, uv —
// texture, ...). The values start at 0 ("" for strings). An attribute with the same name and owner is replaced. P is
// always a float of size 3
GN_DECL gnAddAttribute(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info);

// HAPI_DeleteAttribute: removes an attribute of attr_info->owner (P cannot be removed)
GN_DECL gnDeleteAttribute(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info);

// HAPI_SetAttribute{Int,Int64,Float,Float64}Data: the values of elements [start, start + length) of attr_info->owner,
// attr_info->tupleSize numbers per element (it must match the attribute). The numbers are converted to the storage of
// the attribute
GN_DECL gnSetAttributeIntData(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info, const int* data_array, int start, int length);

GN_DECL gnSetAttributeInt64Data(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info, const GN_Int64* data_array, int start, int length);

GN_DECL gnSetAttributeFloatData(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info, const float* data_array, int start, int length);

GN_DECL gnSetAttributeFloat64Data(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info, const double* data_array, int start, int length);

// HAPI_SetAttributeStringData: tupleSize strings per element (NULL — an empty string)
GN_DECL gnSetAttributeStringData(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const char* name,
    const GN_AttributeInfo* attr_info, const char** data_array, int start, int length);

// HAPI_AddGroup / HAPI_DeleteGroup: a point, primitive or edge group
GN_DECL gnAddGroup(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, GN_GroupType group_type,
    const char* group_name);

GN_DECL gnDeleteGroup(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, GN_GroupType group_type,
    const char* group_name);

// HAPI_SetGroupMembership: points and primitives — 1 (in the group) or 0 per element of [start, start + length).
// Edges (unlike HAPI, the same way as gnGetGroupMembership returns them) — pairs of point indices, 2 numbers per edge;
// start and length are edge indices
GN_DECL gnSetGroupMembership(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, GN_GroupType group_type,
    const char* group_name, const int* membership_array, int start, int length);

// Curves of a curve part (HAPI_SetCurveInfo / Counts / Orders / Knots). info->curveCount must equal the faceCount of the
// part; info->order — 2..11 for every curve, or 0 with per-curve orders from gnSetCurveOrders (ignored for LINEAR).
// As in HAPI (checked in Houdini 21):
//  - LINEAR — polylines; isClosed — closed polygons (they are read back as a mesh part); isPeriodic — an open polyline
//    that repeats its first point at the end;
//  - NURBS — open, with the knots of gnSetCurveKnots when hasKnots is set (order + CV count knots per curve, one curve
//    after another), otherwise the uniform HAPI knots 0, 0, 1, 2, ..., K, K (the curve does not reach its end CVs);
//    isClosed — a closed periodic curve with uniform knots (given knots are not used); isPeriodic does nothing;
//  - BEZIER — the knots are not used; an open curve needs k * (order - 1) + 1 CVs, a closed one (isClosed)
//    k * (order - 1); isPeriodic — an open curve that repeats its first CV.
// A curve Houdini would skip (too few CVs for its order, a CV count that does not fit Bezier segments) fails
// gnCommitGeo. Rational curves: a point attribute Pw (the CV weights), as in Houdini
GN_DECL gnSetCurveInfo(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const GN_CurveInfo* info);

// The number of CVs of each curve (as gnSetFaceCounts)
GN_DECL gnSetCurveCounts(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const int* counts_array, int start,
    int length);

GN_DECL gnSetCurveOrders(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const int* orders_array, int start,
    int length);

// Set the counts and orders first; start and length are knot indices
GN_DECL gnSetCurveKnots(const GN_SessionId, GN_NodeId node_id, GN_PartId part_id, const float* knots_array, int start,
    int length);

// HAPI_CommitGeo: builds the geometry of the description and locks the node with it; the node and the nodes after it
// become dirty (cook them to see it). An incomplete description (a face count or a vertex not set, the counts not
// adding up to vertexCount) or an invalid curve — GN_RESULT_INVALID_ARGUMENT, the node keeps its geometry
GN_DECL gnCommitGeo(const GN_SessionId, GN_NodeId node_id);

// HAPI_RevertGeo: unlocks the node — it cooks its operator again (an input node, a Null SOP, passes its input on);
// the description is dropped
GN_DECL gnRevertGeo(const GN_SessionId, GN_NodeId node_id);

// The session graph (as HAPI_SaveHIPFile / HAPI_LoadHIPFile): all /obj nodes with parameters, expressions, connections
// and time — as JSON. Parameters are saved by name (menus — by item token), only those that differ from their defaults.
// Loading replaces the session graph (the children of /obj are deleted); the whole file is parsed before the session
// changes — on a parse error the graph stays as it was (GN_RESULT_FAILURE). Unknown parameters are skipped; nodes,
// connections that could not be created and invalid expressions are warnings in the GN_STATUS_CALL_RESULT status
// string, the result is success. cook_on_load — queue a cook of all nodes. File paths are UTF-8. Graph files are *.gng
// (the library does not check the extension).
// Demo edition: saving (gnSaveGraph, gnGetGraphString*) is disabled, gnCreateNode creates at most 20 nodes, a graph with
// more than 20 nodes opens only from a demo scene (by file name); a refusal returns GN_RESULT_DEMO_LIMIT, the text is in
// GN_STATUS_CALL_RESULT
GN_DECL gnSaveGraph(const GN_SessionId, const char* file_path);
GN_DECL gnLoadGraph(const GN_SessionId, const char* file_path, GN_Bool cook_on_load);
// The same through a string: first the buffer length (with the terminating zero), then the string of the last
// serialization itself
GN_DECL gnGetGraphStringBufLength(const GN_SessionId, int* buffer_length);
GN_DECL gnGetGraphString(const GN_SessionId, char* string_value, int length);
GN_DECL gnLoadGraphString(const GN_SessionId, const char* json, GN_Bool cook_on_load);

// Assets (not from HAPI; as a Houdini digital asset or hou.Node.saveItemsToFile / loadItemsFromFile): a SOP subnet with
// all its children, parameters, spare parameters, expressions, connections and flags inside — as JSON (format
// geonodus.asset, files *.gna; graph files are *.gng, the library does not check extensions). Node paths are relative
// to the network that holds the subnet; the connections of the subnet itself and its flags are not saved; ch() paths
// that lead into the subnet are saved relative to the node of the expression, so the asset works in any network, ch()
// paths to other nodes stay as they are. Saving a node that is not a SOP subnet — GN_RESULT_INVALID_ARGUMENT.
// Loading creates the subnet in parent_node_id (a geo object or a SOP subnet; a taken name gets the next number) and
// returns it in new_node_id; the whole file is parsed before the session changes — on an error nothing is created.
// Unknown parameters are skipped, nodes, connections and expressions that could not be created are warnings in the
// GN_STATUS_CALL_RESULT status string. cook_on_load — queue a cook of the subnet. File paths are UTF-8.
// Demo edition: all asset functions (saving and loading) are disabled — GN_RESULT_DEMO_LIMIT
GN_DECL gnSaveAsset(const GN_SessionId, GN_NodeId node_id, const char* file_path);
GN_DECL gnLoadAsset(const GN_SessionId, GN_NodeId parent_node_id, const char* file_path, GN_Bool cook_on_load,
    GN_NodeId* new_node_id);
// The same through a string: first the buffer length (with the terminating zero), then the string of the last
// serialization itself
GN_DECL gnGetAssetStringBufLength(const GN_SessionId, GN_NodeId node_id, int* buffer_length);
GN_DECL gnGetAssetString(const GN_SessionId, char* string_value, int length);
GN_DECL gnLoadAssetString(const GN_SessionId, GN_NodeId parent_node_id, const char* json, GN_Bool cook_on_load,
    GN_NodeId* new_node_id);

// Images (as HAPI_RenderTextureToImage, HAPI_GetImageInfo, HAPI_SetImageInfo, HAPI_GetImagePlanes,
// HAPI_ExtractImageToFile / ToMemory, HAPI_GetImageMemoryBuffer). Only the Maps Baker SOP (maps_baker) renders images:
// gnRenderTextureToImage cooks its inputs and bakes into memory of the node either the map of parm_id (a map toggle
// such as bAO, its name parameter, or a sCustomAttribute# parameter) or, with parm_id = -1, all enabled maps. Every
// map is a plane named as the map name parameter ("ao"; with Output UDIMs "ao.1001"); the planes have the same
// resolution. The previous images of the node are released. A plane is released once it is extracted; the rest are
// released by the next render or with the node. A bake error is GN_RESULT_FAILURE, its text is in
// GN_STATUS_CALL_RESULT. Not a Maps Baker node — GN_RESULT_INVALID_ARGUMENT.
GN_DECL gnRenderTextureToImage(const GN_SessionId, GN_NodeId node_id, GN_ParmId parm_id);
// Image description; no images — GN_RESULT_FAILURE. gnSetImageInfo changes the output format of the extraction:
// dataFormat (INT8, INT16 or FLOAT32), packing and interleaved; the resolution must stay the same
GN_DECL gnGetImageInfo(const GN_SessionId, GN_NodeId node_id, GN_ImageInfo* image_info);
GN_DECL gnSetImageInfo(const GN_SessionId, GN_NodeId node_id, const GN_ImageInfo* image_info);
GN_DECL gnGetImagePlaneCount(const GN_SessionId, GN_NodeId node_id, int* image_plane_count);
GN_DECL gnGetImagePlanes(const GN_SessionId, GN_NodeId node_id, GN_StringHandle* image_planes, int image_plane_count);
// Writes a plane (image_planes — one plane name) to image_file_folder_path/image_file_name (UTF-8; empty name — the
// plane name with the extension of the format); format: GN_PNG_FORMAT_NAME, GN_EXR_FORMAT_NAME, GN_RAW_FORMAT_NAME or
// nullptr (PNG). The full path is returned as a string handle
GN_DECL gnExtractImageToFile(const GN_SessionId, GN_NodeId node_id, const char* image_file_format_name,
    const char* image_planes, const char* destination_folder_path, const char* destination_file_name,
    int* destination_file_path);
// Encodes a plane into a memory buffer of the session node; its size is returned, the bytes — gnGetImageMemoryBuffer
// (the buffer is released after that call)
GN_DECL gnExtractImageToMemory(const GN_SessionId, GN_NodeId node_id, const char* image_file_format_name,
    const char* image_planes, int* buffer_size);
GN_DECL gnGetImageMemoryBuffer(const GN_SessionId, GN_NodeId node_id, char* buffer, int length);

#endif // GEONODUS_H
