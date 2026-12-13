"""Join an author's specific-hypothesis finding to its measured experiment."""
import json
from pathlib import Path

from windows_tracking import inside, sha


def read_evidence(root, name):
    payload = inside(root, name).read_bytes()
    return json.loads(payload), sha(payload)


def authored_verdict(record):
    """Prefer an explicit decision. Keep unlabelled prose in the author's words."""
    decision = record.get('specific_prediction_confirmed')
    observation = record.get('observation') or record.get('causal_result') or record.get('outcome')
    if not isinstance(observation, str) or not observation.strip():
        observation = None
    if type(decision) is bool:
        return ('confirmed' if decision else 'rejected'), observation
    text = decision if isinstance(decision, str) else observation
    if isinstance(text, str) and text.strip():
        label = text.strip().split(':', 1)[0].lower()
        status = label if label in ('confirmed', 'rejected', 'partial', 'inconclusive') else 'reviewed'
        return status, text
    return None


def evidence_binding(record, report, review_sha):
    """A bare function hash cannot distinguish trials which emitted identical code."""
    bound = False
    if 'review_sha256' in record:
        if record['review_sha256'] != review_sha:
            raise ValueError('Hypothesis review digest differs from experiment review')
        bound = True
    for field in ('candidate_snapshot', 'candidate'):
        if field in record:
            if record[field] != report['candidate_snapshot']:
                raise ValueError('Hypothesis review identifies a different candidate')
            bound = True
    parent = report.get('parent_comparison')
    if parent:
        parent_bound = False
        for field in ('parent_snapshot', 'parent'):
            if field in record:
                if record[field] != parent['snapshot']:
                    raise ValueError('Hypothesis review identifies a different parent')
                parent_bound = True
        bound = bound and (parent_bound or 'review_sha256' in record)
    return bound


def joint_evidence(root, root_rva, pins):
    """Older split reviews bind their causal evidence and outcome in one blocker."""
    witness = None
    for path in sorted((root / 'build').glob('*/blocker.json')):
        name = path.relative_to(root).as_posix()
        try:
            record, digest = read_evidence(root, name)
            number = int(str(record['rva']), 0)
            evidence = record['evidence']
        except (KeyError, ValueError, OSError, TypeError):
            continue
        if number != root_rva or not isinstance(evidence, dict):
            continue
        if any(evidence[p] != pins[p] for p in pins.keys() & evidence.keys()):
            raise ValueError('Changed hypothesis evidence pinned by ' + name)
        if pins.keys() <= evidence.keys():
            witness = name, digest
    return witness


def specific_hypothesis(root, review_name, review_sha, report, description):
    result = dict(description=description, status='pending', evidence={review_name: review_sha},
                  candidate_snapshot=report['candidate_snapshot'])
    if not report['experiment_valid'] or report['prediction']['met'] is None:
        result['status'] = 'unmeasured'
        return result
    verdict = authored_verdict(report['prediction'])
    if verdict is None:
        directory = Path(review_name).parent
        pins = {}
        causal_bound = False
        for filename in ('causal-review.json', 'outcome.json'):
            name = (directory / filename).as_posix()
            if not inside(root, name).is_file():
                continue
            record, digest = read_evidence(root, name)
            if not isinstance(record, dict):
                raise ValueError('Expected a hypothesis review object: ' + name)
            if Path(review_name).name != 'review.json' and record.get('review_sha256') != review_sha:
                continue
            bound = evidence_binding(record, report, review_sha)
            if filename == 'causal-review.json':
                causal_bound = bound
            pins[name] = digest
            decision = authored_verdict(record)
            if decision is None:
                continue
            witness = joint_evidence(root, report['root_rva'], pins)
            if witness:
                pins[witness[0]] = witness[1]
                bound = bound or causal_bound
            if bound:
                if 'evidence' in record:
                    supporting = record['evidence']
                    if not isinstance(supporting, dict):
                        raise ValueError('Expected hypothesis evidence paths mapped to SHA-256')
                    for linked, expected in supporting.items():
                        if sha(inside(root, linked).read_bytes()) != expected:
                            raise ValueError('Changed hypothesis review evidence: ' + linked)
                    pins.update(supporting)
                verdict = decision
                result['evidence'].update(pins)
                break
        if verdict is None and pins:
            result['reason'] = 'No candidate-bound specific verdict in the retained review'
    if verdict is not None:
        result['status'], result['observation'] = verdict
    return result
