#include "Tree.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "CompilerMemory.h"
#include "OccamOut.h"

tTree TreeRoot;
int ExtnModes;

tUsage UpdateUsage(tUsage old, tUsage new)
{
    if ((old == xxInput && new == xxOutput) ||
        (old == xxOutput && new == xxInput))
        return xxInOut;
    if (old == xxInput || old == xxOutput)
        return old;
    return new;
}

typedef enum {
    FieldEnd, FieldInt, FieldBool, FieldPosition, FieldSymbol, FieldIdent,
    FieldString, FieldType, FieldNodeName, FieldLinearExpr, FieldBytes, FieldTree
} FieldFormat;

#define FORMAT_int FieldInt
#define FORMAT_bool FieldBool
#define FORMAT_tPosition FieldPosition
#define FORMAT_tSymbol FieldSymbol
#define FORMAT_tIdent FieldIdent
#define FORMAT_tStringRef FieldString
#define FORMAT_tType FieldType
#define FORMAT_tChain FieldNodeName
#define FORMAT_tFrame FieldNodeName
#define FORMAT_tChoiceList FieldNodeName
#define FORMAT_tIfType FieldNodeName
#define FORMAT_pLinExpr FieldLinearExpr
#define FORMAT_tConstArray FieldBytes
#define FORMAT_tLang FieldBytes
#define FORMAT_tParType FieldBytes
#define FORMAT_tParUsage FieldBytes
#define FORMAT_tUsage FieldBytes
#define FORMAT_tValue FieldBytes
#define FORMAT_tTree FieldTree

typedef struct {
    const char *name;
    size_t offset;
    size_t size;
    FieldFormat format;
    Tree_tKind child_kind;
} TreeField;

#define NO_FIELD header
#define TREE_FIELD(type, field, child, node) \
    {#field, offsetof(y##node, field), sizeof(type), FORMAT_##type, child},
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) \
    static const TreeField fields_##name[] = {fields(TREE_FIELD, name) {0}};
#include "TreeNodes.def"
#undef TREE_NODE
#undef TREE_FIELD

/* A zero offset denotes the header, so it cannot name a field. */
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) \
    [k##name] = {sizeof(y##name), k##last, fields_##name, \
                 sizeof(fields_##name) / sizeof(TreeField) - 1, \
                 offsetof(y##name, reverse), offsetof(y##name, dump_last)},
typedef struct {
    size_t size;
    Tree_tKind last_subtype;
    const TreeField *fields;
    size_t field_count;
    size_t reverse_link;
    size_t dump_last;
} TreeLayout;
static const TreeLayout layouts[TreeKindCount] = {
#include "TreeNodes.def"
};
#undef TREE_NODE
#undef TREE_FIELD
#undef NO_FIELD

char *const Tree_NodeName[TreeKindCount] = {
    [0] = "NoTree",
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) [k##name] = #name,
#include "TreeNodes.def"
#undef TREE_NODE
};

/* The type checker copies the aligned prefix of a related node. */
#define TREE_ALIGNMENT _Alignof(union Tree_Node)
#define NODE_SLOT_SIZE(type) \
    ((sizeof(type) + TREE_ALIGNMENT - 1) / TREE_ALIGNMENT * TREE_ALIGNMENT)
const unsigned short Tree_NodeSize[TreeKindCount] = {
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) \
    [k##name] = NODE_SLOT_SIZE(y##name),
#include "TreeNodes.def"
#undef TREE_NODE
};

enum { TreeBlockSize = 20480 };
_Static_assert(NODE_SLOT_SIZE(union Tree_Node) <= TreeBlockSize,
               "tree node does not fit in the arena");
typedef struct TreeBlock {
    struct TreeBlock *previous;
    size_t used;
    _Alignas(union Tree_Node) unsigned char storage[TreeBlockSize];
} TreeBlock;

static TreeBlock *blocks;

static bool ValidKind(Tree_tKind kind)
{
    return kind > 0 && kind < TreeKindCount;
}

tTree MakeTree(Tree_tKind kind)
{
    if (!ValidKind(kind)) {
        fprintf(stderr, "Invalid syntax tree kind %u\n", (unsigned)kind);
        exit(EXIT_FAILURE);
    }

    size_t slot = Tree_NodeSize[kind];
    if (!blocks || slot > sizeof(blocks->storage) - blocks->used) {
        TreeBlock *block = CompilerAlloc(sizeof(*block));
        block->previous = blocks;
        block->used = 0;
        blocks = block;
    }
    tTree node = (tTree)(void *)(blocks->storage + blocks->used);
    blocks->used += slot;
    memset(node, 0, slot);
    node->Kind = kind;
    return node;
}

bool Tree_IsType(tTree tree, Tree_tKind kind)
{
    return tree && ValidKind(kind) && tree->Kind >= kind &&
           tree->Kind <= layouts[kind].last_subtype;
}

#define TREE_INIT(...) __VA_ARGS__
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) \
    tTree m##name params { tTree node = MakeTree(k##name); TREE_INIT init return node; }
#include "TreeNodes.def"
#undef TREE_NODE
#undef TREE_INIT

static tTree *TreeLink(tTree node, size_t offset)
{
    return (tTree *)(void *)((unsigned char *)node + offset);
}

tTree ReverseTree(tTree tree)
{
    tTree first = tree;
    tTree reversed = NoTree;

    while (tree && ValidKind(tree->Kind) && layouts[tree->Kind].reverse_link) {
        tTree *link = TreeLink(tree, layouts[tree->Kind].reverse_link);
        tTree next = *link;
        *link = reversed;
        reversed = tree;
        tree = next;
    }
    if (!reversed)
        return first;
    *TreeLink(first, layouts[first->Kind].reverse_link) = tree;
    return reversed;
}

typedef struct {
    const TreeField *fields;
    const TreeField *last;
    size_t count;
} FieldIterator;

static FieldIterator Fields(tTree node, bool dump_order)
{
    if (!ValidKind(node->Kind))
        return (FieldIterator){0};

    const TreeLayout *kind = &layouts[node->Kind];
    FieldIterator iterator = {kind->fields, NULL, kind->field_count};
    if (dump_order && kind->dump_last)
        for (size_t i = 0; i < iterator.count; ++i)
            if (iterator.fields[i].offset == kind->dump_last)
                iterator.last = &iterator.fields[i];
    return iterator;
}

static const TreeField *NextField(FieldIterator *iterator)
{
    while (iterator->count) {
        const TreeField *field = iterator->fields++;
        --iterator->count;
        if (field != iterator->last)
            return field;
    }
    const TreeField *last = iterator->last;
    iterator->last = NULL;
    return last;
}

static const TreeField *NextChild(FieldIterator *iterator)
{
    const TreeField *field;
    while ((field = NextField(iterator)))
        if (field->child_kind)
            return field;
    return NULL;
}

/* Count only structural edges. Two references suffice to mark a shared node. */
static void CountReferences(tTree node)
{
    while (node) {
        if (node->header.references) {
            node->header.references = 2;
            return;
        }
        node->header.references = 1;
        FieldIterator iterator = Fields(node, true);
        const TreeField *field = NextChild(&iterator);
        if (!field)
            return;

        const TreeField *next;
        while ((next = NextChild(&iterator))) {
            CountReferences(*TreeLink(node, field->offset));
            field = next;
        }
        node = *TreeLink(node, field->offset);
    }
}

typedef struct {
    tTree node;
    FieldIterator fields;
} TraversalFrame;

static void Walk(tTree node, Tree_tProcTree visit, bool bottom_up)
{
    CountReferences(node);
    TraversalFrame *path = NULL;
    uint32_t capacity = 0;
    uint32_t depth = 0;

    while (node || depth) {
        if (node && node->header.references) {
            node->header.references = 0;
            if (!bottom_up)
                visit(node);
            if (depth == capacity)
                path = GrowCompilerArray(path, &capacity, sizeof(*path));
            path[depth++] = (TraversalFrame){node, Fields(node, true)};
        }
        node = NoTree;
        if (depth) {
            TraversalFrame *frame = &path[depth - 1];
            const TreeField *child = NextChild(&frame->fields);
            if (child)
                node = *TreeLink(frame->node, child->offset);
            else {
                if (bottom_up)
                    visit(frame->node);
                --depth;
            }
        }
    }
    free(path);
}

void TraverseTreeTD(tTree node, Tree_tProcTree visit)
{
    Walk(node, visit, false);
}

void TraverseTreeBU(tTree node, Tree_tProcTree visit)
{
    Walk(node, visit, true);
}

typedef struct {
    tTree original;
    tTree copy;
} CopyEntry;

typedef struct {
    CopyEntry *entries;
    uint32_t capacity;
    uint32_t count;
} CopyContext;

static void CopyChildren(tTree node, tTree *destination, CopyContext *context)
{
    while (node) {
        if (node->header.references == 0) {
            for (uint32_t i = 0; i < context->count; ++i)
                if (context->entries[i].original == node) {
                    *destination = context->entries[i].copy;
                    return;
                }
            abort();
        }

        tTree copy = MakeTree(node->Kind);
        memcpy(copy, node, layouts[node->Kind].size);
        copy->header.references = 0;
        *destination = copy;
        if (node->header.references > 1) {
            if (context->count == context->capacity)
                context->entries = GrowCompilerArray(
                    context->entries, &context->capacity, sizeof(*context->entries));
            context->entries[context->count++] = (CopyEntry){node, copy};
        }
        node->header.references = 0;

        FieldIterator iterator = Fields(node, true);
        const TreeField *child = NextChild(&iterator);
        if (!child)
            return;

        const TreeField *next;
        while ((next = NextChild(&iterator))) {
            CopyChildren(*TreeLink(node, child->offset),
                         TreeLink(copy, child->offset), context);
            child = next;
        }
        destination = TreeLink(copy, child->offset);
        node = *TreeLink(node, child->offset);
    }
    *destination = NoTree;
}

tTree CopyTree(tTree node)
{
    CopyContext context = {0};
    tTree copy;
    CountReferences(node);
    CopyChildren(node, &copy, &context);
    free(context.entries);
    return copy;
}

bool CheckTree(tTree node)
{
    if (!node)
        return false;

    bool valid = true;
    TraversalFrame *path = NULL;
    uint32_t capacity = 0;
    uint32_t depth = 0;

    CountReferences(node);
    while (node || depth) {
        if (node && node->header.references) {
            node->header.references = 0;
            if (!ValidKind(node->Kind))
                valid = false;
            if (depth == capacity)
                path = GrowCompilerArray(path, &capacity, sizeof(*path));
            path[depth++] = (TraversalFrame){node, Fields(node, false)};
        }
        node = NoTree;
        if (!depth)
            break;

        TraversalFrame *parent = &path[depth - 1];
        const TreeField *field = NextChild(&parent->fields);
        if (!field) {
            --depth;
            continue;
        }

        node = *TreeLink(parent->node, field->offset);
        if (!Tree_IsType(node, field->child_kind)) {
            fputs("CheckTree: parent = ", stderr);
            WriteTreeNode(stderr, parent->node);
            fprintf(stderr, "\nselector: %s child = ", field->name);
            WriteTreeNode(stderr, node);
            fputc('\n', stderr);
            valid = false;
        }
    }
    free(path);
    return valid;
}

typedef struct {
    tTree *labels;
    uint32_t capacity;
    uint32_t count;
} DumpContext;

static uint32_t Label(DumpContext *context, tTree node)
{
    for (uint32_t i = 0; i < context->count; ++i)
        if (context->labels[i] == node)
            return i + 1;
    if (context->count == context->capacity)
        context->labels = GrowCompilerArray(
            context->labels, &context->capacity, sizeof(*context->labels));
    context->labels[context->count++] = node;
    return context->count;
}

static void WriteSubtree(FILE *file, tTree node, size_t indent, DumpContext *context);

static void WriteHex(FILE *file, const void *value, size_t size)
{
    const unsigned char *bytes = value;
    for (size_t i = 0; i < size; ++i)
        fprintf(file, "%02x ", bytes[i]);
}

static void WriteField(FILE *file, tTree node, const TreeField *field,
                       size_t indent, bool full_tree, DumpContext *context)
{
    const void *value = (const unsigned char *)node + field->offset;
    switch (field->format) {
    case FieldInt:
        fprintf(file, "%d", *(const int *)value);
        break;
    case FieldBool:
        fputc(*(const bool *)value ? 'T' : 'F', file);
        break;
    case FieldPosition:
        WritePosition(file, *(const tPosition *)value);
        break;
    case FieldSymbol: {
        tSymbol symbol = *(const tSymbol *)value;
        tIdent name = symbol ? Symbol(symbol).Id : NoIdent;
        if (name != NoIdent && name != 0)
            WriteIdent(file, name);
        else
            fputs("NoSymbol", file);
        break;
    }
    case FieldIdent: {
        tIdent name = *(const tIdent *)value;
        if (name != NoIdent && name != 0)
            WriteIdent(file, name);
        else
            fputs("NoIdent", file);
        break;
    }
    case FieldString:
        if (*(const tStringRef *)value)
            WriteStrRef(*(const tStringRef *)value);
        break;
    case FieldType:
        if (*(tTree const *)value)
            CodeType(*(tTree const *)value);
        break;
    case FieldNodeName:
        if (*(tTree const *)value)
            fputs(Tree_NodeName[(*(tTree const *)value)->Kind], file);
        break;
    case FieldLinearExpr:
        WriteLinExpr(file, *(const pLinExpr *)value);
        break;
    case FieldBytes:
        WriteHex(file, value, field->size);
        break;
    case FieldTree: {
        tTree child = *(tTree const *)value;
        if (!full_tree && field->child_kind) {
            if (!child)
                fputs("NoTree", file);
            else
                WriteHex(file, value, field->size);
        } else {
            WriteSubtree(file, child, indent, context);
            if (field->child_kind)
                return;
        }
        break;
    }
    case FieldEnd:
        break;
    }
    fputc('\n', file);
}

static const char *NodeName(tTree node)
{
    return ValidKind(node->Kind) ? Tree_NodeName[node->Kind] : "Invalid tree kind";
}

static void Selector(FILE *file, const TreeField *field, size_t indent)
{
    fprintf(file, "%*s%-16s = ", (int)indent, "", field->name);
}

void WriteTreeNode(FILE *file, tTree node)
{
    FILE *previous = yyf;
    yyf = file;
    if (!node)
        fputs("NoTree\n", file);
    else {
        DumpContext context = {0};
        fprintf(file, "%s\n", NodeName(node));
        FieldIterator iterator = Fields(node, false);
        const TreeField *field;
        while ((field = NextField(&iterator))) {
            Selector(file, field, 0);
            WriteField(file, node, field, 0, false, &context);
        }
        free(context.labels);
    }
    yyf = previous;
}

static void WriteSubtree(FILE *file, tTree node, size_t indent, DumpContext *context)
{
    for (;;) {
        if (!node) {
            fputs(" NoTree\n", file);
            return;
        }
        if (node->header.references == 0) {
            fprintf(file, "^%u\n", (unsigned)Label(context, node));
            return;
        }
        if (node->header.references > 1)
            fprintf(file, "\n%06u:%*s", (unsigned)Label(context, node),
                    indent > 7 ? (int)(indent - 7) : 0, "");
        else
            fputc(' ', file);

        node->header.references = 0;
        fprintf(file, "%s\n", NodeName(node));
        indent += 2;
        FieldIterator iterator = Fields(node, true);
        const TreeField *field = NextField(&iterator);
        while (field) {
            const TreeField *next = NextField(&iterator);
            Selector(file, field, indent);
            if (!next && field->child_kind)
                break;
            WriteField(file, node, field, indent, true, context);
            field = next;
        }
        if (!field)
            return;
        node = *TreeLink(node, field->offset);
    }
}

void WriteTree(FILE *file, tTree node)
{
    FILE *previous = yyf;
    yyf = file;
    DumpContext context = {0};
    CountReferences(node);
    WriteSubtree(file, node, 0, &context);
    free(context.labels);
    yyf = previous;
}

/* The query accepts prefixes and a trailing space after a complete word. */
static bool MatchesCommand(const char *command, const char *word)
{
    size_t length = strlen(command);
    if (length && command[length - 1] == ' ')
        return length - 1 == strlen(word) && strncmp(command, word, length - 1) == 0;
    return strncmp(command, word, length) == 0;
}

void QueryTree(tTree node)
{
    tTree *parents = NULL;
    uint32_t capacity = 0;
    uint32_t depth = 0;
    char command[128];
    bool show = true;
    for (;;) {
        if (show)
            WriteTreeNode(stdout, node);
        show = false;
        fputs("? ", stdout);
        fflush(stdout);
        if (!fgets(command, sizeof(command), stdin)) {
            fputs("QueryTree: eof reached\n", stderr);
            break;
        }
        size_t length = strlen(command);
        if (length && command[length - 1] != '\n' && !feof(stdin)) {
            int ch;
            do {
                ch = fgetc(stdin);
            } while (ch != '\n' && ch != EOF);
            continue;
        }
        if (!length || command[length - 1] != '\n') {
            fputs("QueryTree: eof reached\n", stderr);
            break;
        }
        command[length - 1] = '\0';
        if (MatchesCommand(command, "parent")) {
            if (!depth)
                break;
            node = parents[--depth];
            show = true;
        } else if (MatchesCommand(command, "quit")) {
            break;
        } else if (node) {
            FieldIterator iterator = Fields(node, false);
            const TreeField *field;
            while ((field = NextChild(&iterator))) {
                if (!MatchesCommand(command, field->name))
                    continue;
                if (depth == capacity)
                    parents = GrowCompilerArray(parents, &capacity, sizeof(*parents));
                parents[depth++] = node;
                node = *TreeLink(node, field->offset);
                show = true;
                break;
            }
        }
    }
    free(parents);
}
