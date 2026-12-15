"""Tests using a small fake collection; no database connection needed."""
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace, ModuleType
# Use tiny substitutes for PyMongo classes only when PyMongo is not installed.
try:
    import pymongo
except ImportError:
    fake_pymongo = ModuleType("pymongo")
    fake_pymongo.ASCENDING = 1
    fake_pymongo.MongoClient = object
    fake_errors = ModuleType("pymongo.errors")
    fake_errors.PyMongoError = type("PyMongoError", (Exception,), {})
    sys.modules["pymongo"] = fake_pymongo
    sys.modules["pymongo.errors"] = fake_errors
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from animal_shelter import AnimalShelter, valid_query
from rescue_filters import build_filter

class FakeCursor:
    def __init__(self, rows): self.rows = rows
    def sort(self, field, direction): self.rows.sort(key=lambda r: r[field]); return self
    def skip(self, n): self.rows = self.rows[n:]; return self
    def limit(self, n): self.rows = self.rows[:n]; return self
    def __iter__(self): return iter(self.rows)

class FakeCollection:
    def __init__(self):
        self.rows = [{"animal_id": str(i).zfill(2), "name": "Dog"} for i in range(25)]
        self.last_query = None
        self.index_names = []
    def find(self, query, projection): self.last_query = query; return FakeCursor(self.rows.copy())
    def count_documents(self, query): return 25
    def aggregate(self, steps): return [{"_id": "Labrador Retriever Mix", "count": 4}]
    def create_index(self, fields, name): self.index_names.append(name)
    def insert_one(self, data): return SimpleNamespace(acknowledged=True)
    def update_many(self, query, update): return SimpleNamespace(modified_count=2)
    def delete_many(self, query): return SimpleNamespace(deleted_count=1)

class DatabaseTests(unittest.TestCase):
    def setUp(self):
        self.fake = FakeCollection(); self.db = AnimalShelter(collection=self.fake)
    def test_pagination(self): self.assertEqual([r["animal_id"] for r in self.db.read_page({}, 1, 10)], [str(i).zfill(2) for i in range(10, 20)])
    def test_last_page(self): self.assertEqual(len(self.db.read_page({}, 2, 10)), 5)
    def test_page_rejected(self):
        for size in [0, 51]:
            with self.assertRaises(ValueError): self.db.read_page({}, 0, size)
        with self.assertRaises(ValueError): self.db.read_page({}, -1, 10)
    def test_query_rejected(self):
        for query in [{"$where": "bad"}, {"breed": {"$ne": "a"}}, {"unknown": 5}, None]:
            self.assertFalse(valid_query(query))
    def test_query_allowed(self): self.assertTrue(valid_query({"animal_type": "Dog", "breed": {"$in": ["Labrador Retriever Mix"]}}))
    def test_count(self): self.assertEqual(self.db.count({}), 25)
    def test_aggregation(self): self.assertEqual(self.db.breed_counts({})[0]["count"], 4)
    def test_safe_update(self):
        self.assertEqual(self.db.update({}, {"name": "X"}), 0)
        self.assertEqual(self.db.update({"animal_id": "1"}, {"$set": 3}), 0)
        self.assertEqual(self.db.update({"animal_id": "1"}, {"name": "X"}), 2)
    def test_safe_delete(self):
        self.assertEqual(self.db.delete({}), 0)
        self.assertEqual(self.db.delete({"animal_id": "1"}), 1)
    def test_indexes(self):
        self.db.create_indexes(); self.assertEqual(len(self.fake.index_names), 3)
    def test_filters(self):
        self.assertEqual(build_filter("Reset"), {})
        self.assertEqual(build_filter("Water Rescue")["animal_type"], "Dog")
        with self.assertRaises(ValueError): build_filter("Unknown")

if __name__ == "__main__": unittest.main()
