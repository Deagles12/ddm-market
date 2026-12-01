"""Inspect a market journal and produce a recovery report without modifying the profile."""
import argparse
import json
from pathlib import Path


def read(root, name):
    path = root / name
    try:
        data = json.loads(path.read_text(encoding='utf-8-sig'))
        if not isinstance(data, dict):
            return None, 'not an object'
        return data, 'readable'
    except FileNotFoundError:
        return None, 'absent'
    except (ValueError, OSError) as exc:
        return None, str(exc)


def report(root):
    state, state_status = read(root, 'Ledger.json')
    backup, backup_status = read(root, 'Ledger.previous.json')
    journal, journal_status = read(root, 'Pending.json')
    state_rev = state.get('Revision') if state else None
    journal_rev = journal.get('Revision') if journal else None
    classification = 'review_required'
    if state and state.get('Pending', '') == '' and journal_status == 'absent':
        classification = 'no_pending_marker'
    elif state and journal and type(state_rev) is int and type(journal_rev) is int:
        if state_rev == journal_rev + 1 and not state.get('Pending'):
            classification = 'ledger_commit_present_inventory_unverified'
        elif state_rev == journal_rev and state.get('Pending') == journal.get('Entry'):
            classification = 'inventory_mutation_possible'
    return {'Classification': classification, 'Ledger': state_status,
            'Backup': backup_status, 'Journal': journal_status, 'LedgerRevision': state_rev,
            'BackupRevision': backup.get('Revision') if backup else None,
            'JournalRevision': journal_rev,
            'InventoryVerified': False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile', type=Path, help='Folder containing Ledger.json and Pending.json')
    args = parser.parse_args()
    print(json.dumps(report(args.profile), indent=2))


if __name__ == '__main__':
    main()
