"""Database operations for the Grazioso Salvare dashboard."""
import os
from pymongo import MongoClient, ASCENDING
from pymongo.errors import PyMongoError

# Only these fields and comparison operators can be used for dashboard searches.
SEARCH_FIELDS = {"animal_type", "breed", "sex_upon_outcome", "age_upon_outcome_in_weeks", "animal_id", "name"}
COMPARE_OPS = {"$in", "$gte", "$lte", "$eq"}
EDIT_FIELDS = {"name", "breed", "animal_type", "sex_upon_outcome", "age_upon_outcome_in_weeks"}
DISPLAY_FIELDS = {"animal_id": 1, "name": 1, "animal_type": 1, "breed": 1,
                  "sex_upon_outcome": 1, "age_upon_outcome_in_weeks": 1,
                  "location_lat": 1, "location_long": 1, "_id": 0}


def valid_query(query):
    if not isinstance(query, dict):
        return False
    for field, value in query.items():
        if field not in SEARCH_FIELDS:
            return False
        if isinstance(value, dict):
            if not value or any(op not in COMPARE_OPS for op in value):
                return False
            if any(isinstance(v, (dict, list)) for op, v in value.items() if op != "$in"):
                return False
            if "$in" in value and (not isinstance(value["$in"], list)
                                     or len(value["$in"]) > 50
                                     or any(not isinstance(v, str) for v in value["$in"])):
                return False
        elif not isinstance(value, (str, int, float)) or isinstance(value, bool):
            return False
    return True


class AnimalShelter:
    def __init__(self, username=None, password=None, *, collection=None):
        # An injected collection makes the database logic easy to test without a server.
        if collection is not None:
            self.collection = collection
            self.client = None
            return
        username = username or os.getenv("AAC_DB_USER")
        password = password or os.getenv("AAC_DB_PASSWORD")
        if not username or not password:
            raise ValueError("Set AAC_DB_USER and AAC_DB_PASSWORD before connecting")
        self.client = MongoClient(host=os.getenv("AAC_DB_HOST", "localhost"),
                                  port=int(os.getenv("AAC_DB_PORT", "27017")),
                                  username=username, password=password,
                                  authSource="admin", serverSelectionTimeoutMS=5000)
        self.database = self.client["aac"]
        self.collection = self.database["animals"]

    def create(self, data):
        if not isinstance(data, dict) or not data or any(k.startswith("$") or "." in k for k in data):
            return False
        try:
            return bool(self.collection.insert_one(data).acknowledged)
        except PyMongoError:
            return False

    def read(self, query):
        # Compatibility with the original assignment; use read_page for dashboards.
        if not valid_query(query):
            return []
        try:
            return list(self.collection.find(query, DISPLAY_FIELDS).limit(100))
        except PyMongoError:
            return []

    def read_page(self, query, page=0, page_size=10):
        if not valid_query(query) or type(page) is not int or type(page_size) is not int:
            raise ValueError("Invalid query or page number")
        if page < 0 or not 1 <= page_size <= 50:
            raise ValueError("Page size must be between 1 and 50")
        cursor = (self.collection.find(query, DISPLAY_FIELDS)
                  .sort("animal_id", ASCENDING)
                  .skip(page * page_size).limit(page_size))
        return list(cursor)

    def count(self, query):
        if not valid_query(query):
            raise ValueError("Invalid search")
        return self.collection.count_documents(query)

    def breed_counts(self, query, max_groups=12):
        if not valid_query(query):
            raise ValueError("Invalid search")
        return list(self.collection.aggregate([
            {"$match": query}, {"$group": {"_id": "$breed", "count": {"$sum": 1}}},
            {"$sort": {"count": -1}}, {"$limit": max_groups}
        ]))

    def update(self, query, update_data):
        if not valid_query(query) or not query or not isinstance(update_data, dict) or not update_data:
            return 0
        if any(k not in EDIT_FIELDS for k in update_data):
            return 0
        try:
            return self.collection.update_many(query, {"$set": update_data}).modified_count
        except PyMongoError:
            return 0

    def delete(self, query):
        if not valid_query(query) or not query:
            return 0
        try:
            return self.collection.delete_many(query).deleted_count
        except PyMongoError:
            return 0

    def create_indexes(self):
        # Index the fields used by rescue searches and the stable page order.
        self.collection.create_index([("animal_id", ASCENDING)], name="animal_id_idx")
        self.collection.create_index([("animal_type", ASCENDING),
                                      ("sex_upon_outcome", ASCENDING),
                                      ("age_upon_outcome_in_weeks", ASCENDING)], name="rescue_filter_idx")
        self.collection.create_index([("breed", ASCENDING)], name="breed_idx")
