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
