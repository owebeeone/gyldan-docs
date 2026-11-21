"""Version-one bootstrap manifest, matching gyldan-core's fixed fixtures."""

from .values import ROOT_CONCEPT_ID, ROOT_PROPERTY_CONCEPT_ID
from .values import PropertyType as T

VALIDATOR_PROPERTY_ID = "e470b9aa-3089-5cf8-a103-06d497f91c29"
NAME_VALIDATOR_JSON = '{"op":"is_identifier","operand":{"kind":"$self"}}'

# identity, name, type, required, owner, shape, target
_DEFINITIONS = (
    (
        "e3cffd5e-dfe4-5611-adf1-a8bce63a5eb6",
        "name",
        T.STRING,
        True,
        "both",
        None,
        None,
    ),
    (
        "5e829a95-8801-5c50-9123-a1505d8c44e2",
        "python_name",
        T.STRING,
        False,
        "both",
        None,
        None,
    ),
    (
        "f3f25d2f-3419-5585-a4d2-3f6641f632e9",
        "properties",
        T.CONCEPT_INSTANCE,
        False,
        "concept",
        "map",
        ROOT_PROPERTY_CONCEPT_ID,
    ),
    (
        "f3876d77-9599-53f7-9f40-a8ae3022697e",
        "extends",
        T.CONCEPT_INSTANCE,
        False,
        "concept",
        "map",
        ROOT_CONCEPT_ID,
    ),
    (
        "3b650e6c-8467-543d-9771-ce9113cac802",
        "property_type",
        T.STRING,
        True,
        "property",
        None,
        None,
    ),
    (
        "9def06b4-4e4e-5edf-8033-83e667f95a0e",
        "required",
        T.BOOLEAN,
        True,
        "property",
        None,
        None,
    ),
    (
        "de459e6c-f541-56ae-a09b-4041d4637ca0",
        "default",
        T.UNKNOWN,
        False,
        "property",
        "scalar",
        None,
    ),
    (
        "730dfd35-5027-5b06-b70d-189adc16e666",
        "shape",
        T.STRING,
        False,
        "property",
        None,
        None,
    ),
    (
        "987953db-2d6c-50d9-9675-07bce176a9d0",
        "element_type",
        T.STRING,
        False,
        "property",
        None,
        None,
    ),
    (
        "4229c350-b547-58b5-90ca-1f163f853645",
        "value_type",
        T.STRING,
        False,
        "property",
        None,
        None,
    ),
    (
        "bb61bdfb-580f-5566-801a-a8c3bcae1686",
        "target_concept",
        T.CONCEPT_INSTANCE,
        False,
        "property",
        None,
        None,
    ),
    (VALIDATOR_PROPERTY_ID, "validator", T.STRING, False, "property", None, None),
)
