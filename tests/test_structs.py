import pytest

from tools.structs import Field, SlotList, Struct, load_structs


def write(tmp_path, text):
    path = tmp_path / "structs.yaml"
    path.write_text(text)
    return str(path)


OBJ = (
    "structs:\n"
    "  obj:\n"
    "    base: null\n"
    "    fields:\n"
    "    - {name: OBJ_STATE, offset: 1, size: 1}\n"
    "    - {name: OBJ_X_POS, offset: 5, size: 2}\n"
)


def test_load_structs_reads_fields(tmp_path):
    structs = load_structs(write(tmp_path, OBJ))
    assert structs["obj"].base is None
    assert structs["obj"].fields == [Field("OBJ_STATE", 1, 1), Field("OBJ_X_POS", 5, 2)]


def test_field_at_finds_inner_offset(tmp_path):
    obj = load_structs(write(tmp_path, OBJ))["obj"]
    assert obj.field_at(6) == ("OBJ_X_POS", 1)
    assert obj.field_at(5) == ("OBJ_X_POS", 0)
    assert obj.field_at(1) == ("OBJ_STATE", 0)
    assert obj.field_at(2) is None


def test_struct_rejects_overlapping_fields():
    with pytest.raises(ValueError, match="overlap"):
        Struct("obj", None, [Field("OBJ_X_POS", 5, 2), Field("OBJ_Y_SUB", 6, 1)])


def test_field_names_must_carry_prefix():
    with pytest.raises(ValueError, match="OBJ_"):
        Struct("obj", None, [Field("X_POS", 5, 2)])


def test_field_names_must_be_upper_snake():
    with pytest.raises(ValueError):
        Struct("obj", None, [Field("OBJ_x_pos", 5, 2)])


def test_struct_base_must_be_a_word_and_not_zero():
    with pytest.raises(ValueError):
        Struct("obj", 0x10000, [Field("OBJ_STATE", 1, 1)])
    with pytest.raises(ValueError):
        Struct("obj", 0, [Field("OBJ_STATE", 1, 1)])


def test_two_structs_may_not_share_a_base(tmp_path):
    text = (
        "structs:\n"
        "  obj:\n    base: 0x0E68\n    fields: [{name: OBJ_STATE, offset: 1, size: 1}]\n"
        "  shot:\n    base: 0x0E68\n    fields: [{name: SHOT_STATE, offset: 1, size: 1}]\n"
    )
    with pytest.raises(ValueError, match="base"):
        load_structs(write(tmp_path, text))


def test_unknown_field_key_is_an_error(tmp_path):
    with pytest.raises(ValueError):
        load_structs(write(tmp_path, OBJ.replace("size: 1}", "size: 1, note: x}")))


def test_missing_file_gives_no_structs(tmp_path):
    assert load_structs(str(tmp_path / "none.yaml")) == {}


def test_project_structs_load():
    import os

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    obj = load_structs(os.path.join(root, "config", "structs.yaml"))["obj"]
    assert obj.base is None
    assert obj.field_at(0x01) == ("OBJ_STATE", 0)
    assert obj.field_at(0x09) == ("OBJ_Y_POS", 1)
    assert obj.field_at(0x12) == ("OBJ_SPRITE_LIST", 0)


LISTED = OBJ + "    lists:\n    - {base: 0x0E68, stride: 0x40, count: 15}\n"


def test_slot_starts_from_lists(tmp_path):
    obj = load_structs(write(tmp_path, LISTED))["obj"]
    starts = obj.slot_starts()
    assert 0x0E68 in starts and 0x0EA8 in starts
    assert 0x0E68 + 14 * 0x40 in starts
    assert 0x0E68 + 15 * 0x40 not in starts


def test_slot_struct_matches_base_struct():
    from tools.structs import slot_struct

    structs = {
        "obj": Struct("obj", None, [], [SlotList(0x0E68, 0x40, 15)]),
        "player": Struct("player", 0x0BA8, []),
    }
    assert slot_struct(structs, 0x0BA8) == "player"
    assert slot_struct(structs, 0x0EA8) == "obj"
    assert slot_struct(structs, 0x0EA9) is None


def test_list_rejects_zero_count(tmp_path):
    with pytest.raises(ValueError, match="count"):
        load_structs(write(tmp_path, OBJ + "    lists:\n    - {base: 0x0E68, stride: 0x40, count: 0}\n"))


def test_list_rejects_unknown_key(tmp_path):
    with pytest.raises(ValueError):
        load_structs(write(tmp_path, OBJ + "    lists:\n    - {base: 0x0E68, stride: 0x40, count: 2, note: x}\n"))


def test_strides_come_from_lists():
    obj = Struct("obj", None, [], [SlotList(0x0E68, 0x40, 15), SlotList(0x1628, 0x30, 16)])
    assert obj.strides() == {0x40, 0x30}


def test_slot_starts_and_strides_are_cached():
    obj = Struct("obj", None, [], [SlotList(0x0E68, 0x40, 15)])
    assert obj.slot_starts() is obj.slot_starts()
    assert obj.strides() is obj.strides()


def test_project_slot_lists_are_seeded():
    import os

    from tools.structs import slot_struct

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    structs = load_structs(os.path.join(root, "config", "structs.yaml"))
    assert slot_struct(structs, 0x1628 + 15 * 0x30) == "obj"
    assert slot_struct(structs, 0x1D08 + 15 * 0x10) == "obj"
    assert slot_struct(structs, 0x0E18) == "obj"
    assert slot_struct(structs, 0x0BA8) == "player"


VARIANTS = (
    "structs:\n"
    "  obj:\n"
    "    base: null\n"
    "    fields:\n"
    "    - {name: OBJ_STATE, offset: 1, size: 1}\n"
    "    - {name: OBJ_X_POS, offset: 5, size: 2}\n"
    "    - {name: OBJ_ANIM_FLAGS, offset: 0x0F, size: 1}\n"
    "  enemy:\n"
    "    extends: obj\n"
    "    fields:\n"
    "    - {name: ENEMY_HP, offset: 0x20, size: 1}\n"
    "  enemy_05:\n"
    "    extends: enemy\n"
    "    drop: [OBJ_ANIM_FLAGS]\n"
    "    fields:\n"
    "    - {name: ENEMY_05_TIMER_HI, offset: 0x0F, size: 1}\n"
    "  item:\n"
    "    extends: obj\n"
    "    fields: []\n"
)


def test_variant_inherits_parent_fields(tmp_path):
    structs = load_structs(write(tmp_path, VARIANTS))
    enemy_05 = structs["enemy_05"]
    assert enemy_05.field_at(5) == ("OBJ_X_POS", 0)
    assert enemy_05.field_at(0x20) == ("ENEMY_HP", 0)
    assert [f.name for f in enemy_05.all_fields()] == ["OBJ_STATE", "OBJ_X_POS", "ENEMY_HP", "ENEMY_05_TIMER_HI"]
    assert structs["obj"].field_at(0x20) is None


def test_variant_drops_field(tmp_path):
    text = VARIANTS.replace("    - {name: ENEMY_05_TIMER_HI, offset: 0x0F, size: 1}\n", "").replace(
        "    drop: [OBJ_ANIM_FLAGS]\n    fields:\n", "    drop: [OBJ_ANIM_FLAGS]\n    fields: []\n"
    )
    structs = load_structs(write(tmp_path, text))
    assert structs["enemy_05"].field_at(0x0F) is None
    assert structs["enemy"].field_at(0x0F) == ("OBJ_ANIM_FLAGS", 0)


def test_variant_own_field_fills_dropped_offset(tmp_path):
    structs = load_structs(write(tmp_path, VARIANTS))
    assert structs["enemy_05"].field_at(0x0F) == ("ENEMY_05_TIMER_HI", 0)


def test_variant_rejects_unknown_parent(tmp_path):
    text = VARIANTS.replace("extends: enemy\n", "extends: nothing\n")
    with pytest.raises(ValueError, match="nothing"):
        load_structs(write(tmp_path, text))


def test_variant_rejects_cycle(tmp_path):
    text = (
        "structs:\n"
        "  a:\n    extends: b\n    fields: []\n"
        "  b:\n    extends: a\n    fields: []\n"
    )
    with pytest.raises(ValueError, match="cycle"):
        load_structs(write(tmp_path, text))


def test_variant_rejects_drop_not_in_parent(tmp_path):
    text = VARIANTS.replace("drop: [OBJ_ANIM_FLAGS]", "drop: [OBJ_NOPE]")
    with pytest.raises(ValueError, match="OBJ_NOPE"):
        load_structs(write(tmp_path, text))


def test_variant_rejects_overlap_with_kept_field(tmp_path):
    text = VARIANTS.replace("    drop: [OBJ_ANIM_FLAGS]\n", "")
    with pytest.raises(ValueError, match="overlap"):
        load_structs(write(tmp_path, text))


def test_variant_rejects_lists(tmp_path):
    text = VARIANTS.replace(
        "  item:\n    extends: obj\n    fields: []\n",
        "  item:\n    extends: obj\n    fields: []\n    lists:\n    - {base: 0x1628, stride: 0x30, count: 4}\n",
    )
    with pytest.raises(ValueError, match="lists"):
        load_structs(write(tmp_path, text))


def test_variant_rejects_base(tmp_path):
    text = VARIANTS.replace("  item:\n    extends: obj\n", "  item:\n    extends: obj\n    base: 0x100\n")
    with pytest.raises(ValueError, match="base"):
        load_structs(write(tmp_path, text))


def test_ancestors_list_self_first(tmp_path):
    structs = load_structs(write(tmp_path, VARIANTS))
    assert structs["enemy_05"].ancestors() == ["enemy_05", "enemy", "obj"]
    assert structs["obj"].ancestors() == ["obj"]


def test_common_struct_finds_nearest_ancestor(tmp_path):
    from tools.structs import common_struct

    structs = load_structs(write(tmp_path, VARIANTS))
    assert common_struct(structs, "enemy_05", "item") == "obj"
    assert common_struct(structs, "enemy_05", "enemy") == "enemy"
    assert common_struct(structs, "enemy", "enemy") == "enemy"
    other = load_structs(write(tmp_path, VARIANTS + "  other:\n    base: null\n    fields: []\n"))
    assert common_struct(other, "enemy_05", "other") is None


def test_variant_rejects_non_string_drop(tmp_path):
    text = VARIANTS.replace("drop: [OBJ_ANIM_FLAGS]", "drop: [5]")
    with pytest.raises(ValueError, match="drop entries must be strings"):
        load_structs(write(tmp_path, text))


def test_field_may_say_which_struct_its_word_holds(tmp_path):
    text = OBJ + "    - {name: OBJ_PARENT, offset: 12, size: 2, holds: obj}\n"
    obj = load_structs(write(tmp_path, text))["obj"]
    assert obj.held_at(12) == "obj"
    assert obj.held_at(13) is None and obj.held_at(5) is None


@pytest.mark.parametrize("tail", ["size: 1, holds: obj", "size: 2, holds: ghost"])
def test_field_that_holds_a_bad_struct_is_an_error(tmp_path, tail):
    with pytest.raises(ValueError, match="holds"):
        load_structs(write(tmp_path, OBJ + "    - {name: OBJ_PARENT, offset: 12, " + tail + "}\n"))
