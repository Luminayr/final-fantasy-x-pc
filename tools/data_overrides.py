"""Decisions of a person for tools/gen_data.py, each with its reason."""


def array(t, n):
    return ["a", n, t[2] if t[0] == "a" else t]


def pick(name, count=None):
    """The declared type with this name, as an array of `count` if given."""
    def choose(g, types):
        t = next(t for t in types if g.l.text(t[2] if t[0] == "a" else t) == name)
        return array(t, count) if count else t
    return choose


def array_of(count):
    return lambda g, types: array(types[0], count)


def used_as(name, count):
    """Bytes that the code casts to a structure with addresses."""
    def choose(g, types):
        return array(next(t for _, t in g.casts.values() if g.l.text(t) == name), count)
    return choose


# End tags of the ordering tables: 16 bytes that are written over the first bytes of a bucket. Its next and last are unused then.
ALIAS = {"g_OpModelOrderingTableEndTag", "g_OpOtBucketLastEndTag", "g_OpWotChainEndTag"}

TYPES = {
    # The five ordering tables follow each other, and op_ot_chain_init runs through all of them.
    "g_OpOtBucketMain": pick("OpChain10", 0x103C),
    "g_OpModelOrderingTable": pick("OpChain10", 0x1000),
    # Ch_InitAll clears 40; labels of members would end it at 36.
    "chrblk": array_of(40),
    # MsCameraInit clears three. The label after the first camera is a member of it.
    "g_MsCameras": pick("MsCameraState", 3),
    # Begins inside the first camera, so the last of its elements would end behind the table. One shows that the layouts agree.
    "g_MsCameraTracks": pick("MsCameraTrackPair", 1),
    # Eight lists each; the lists themselves follow and have no label.
    "g_AbmapStartNodeListsType0": array_of(8), "g_AbmapStartNodeListsType1": array_of(8), "g_AbmapStartNodeListsType2": array_of(8),
    # The second pool (overlays name it D_0054D5EC) belongs to it: opu_init is called with 0 and 1.
    "D_0054D5E8": array_of(2),
    "g_MsBtlDummyChr": used_as("BtlChr", 1),
    "g_MsSEP3DNodeTable": used_as("Q4Node", 16),
    # 32 entries, declared as one.
    "g_AbmapPppProps": pick("T6_PrOps", 32),
}
# Address of a table without a declaration: number of elements.
DISCOVER = {0x325F10: 1}      # one of its members has a label, which would end it
REFUSE = {}        # name: reason
