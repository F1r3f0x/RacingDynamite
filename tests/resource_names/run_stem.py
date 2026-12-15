"""Replay named primitive lookup and its function-scoped control."""
from replay import run


if __name__ == '__main__':
    run('gfx-names-stem-v1', 'Gfx_CopyNamedPrimitiveByStem', '_ProbeStem',
        ('if (matching == length && ((const volatile char *)entry->prefix.name)[matching] == 0)',
         '[matching] == 0', '[matching] == 1'))
