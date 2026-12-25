"""Shared validation boundaries for Python property-definition providers."""

from .errors import NotAcceptable
from .values import PropertyType as T


def validator_value(model_value):
    if model_value.property_type is T.CONCEPT_INSTANCE:
        from gyldan_validator import Reference

        return Reference(model_value.value)
    return model_value.value


def compile_property_validator(document, property_type, default=None):
    from gyldan_validator import Domain, InvalidRule, Result, Rule

    domains = {
        T.STRING: Domain.TEXT,
        T.BYTES: Domain.BYTES,
        T.NUMBER: Domain.NUMBER,
        T.BIGINT: Domain.BIGINT,
        T.BOOLEAN: Domain.BOOLEAN,
        T.NULL: Domain.NULL,
        T.CONCEPT_INSTANCE: Domain.REFERENCE,
        T.UNKNOWN: Domain.ANY,
    }
    try:
        rule = Rule.from_json(document)
        if rule.fields():
            raise NotAcceptable("unsupported_validator")
        rule.check_types(domains[property_type.storage_type])
    except InvalidRule as error:
        raise NotAcceptable("invalid_validator") from error
    if default is not None and rule.evaluate(validator_value(default)) is not Result.PASS:
        raise NotAcceptable("validator_failed")
    return rule


def property_validator_json(validator, property_type, default):
    if validator is None:
        return None

    from gyldan_validator import InvalidRule, Rule

    if not isinstance(validator, Rule):
        raise NotAcceptable("invalid_validator")

    def reject_field(_name):
        raise NotAcceptable("unsupported_validator")

    try:
        document = validator.bind(reject_field).to_json()
    except InvalidRule as error:
        raise NotAcceptable("invalid_validator") from error
    compile_property_validator(document, property_type, default)
    return document
