"""CRUD module for the Austin Animal Center database."""

from pymongo import MongoClient
from pymongo.errors import PyMongoError


class AnimalShelter:
    """Provide create, read, update, and delete operations for the AAC animal database."""

    def __init__(self, username, password):
        """Connect to the AAC MongoDB database and animals collection."""

        self.client = MongoClient(
            host="localhost",
            port=27017,
            username=username,
            password=password,
            authSource="admin"
        )

        self.database = self.client["aac"]
        self.collection = self.database["animals"]

    def create(self, data):
        """
        Insert one document into the animals collection.

        Return True if the document is inserted successfully.
        Return False if the operation fails.
        """

        if not isinstance(data, dict) or not data:
            return False

        try:
            result = self.collection.insert_one(data)
            return result.acknowledged
        except PyMongoError as error:
            print(f"Create operation failed: {error}")
            return False

    def read(self, query):
        """
        Find documents that match the supplied query.

        Return the matching documents as a list.
        Return an empty list if the operation fails.
        """

        if not isinstance(query, dict):
            return []

        try:
            cursor = self.collection.find(query)
            return list(cursor)
        except PyMongoError as error:
            print(f"Read operation failed: {error}")
            return []

    def update(self, query, update_data):
        """
        Update documents that match the supplied query.

        Return the number of documents modified.
        """

        if not isinstance(query, dict) or not isinstance(update_data, dict):
            return 0

        if not query or not update_data:
            return 0

        try:
            result = self.collection.update_many(
                query,
                {"$set": update_data}
            )
            return result.modified_count
        except PyMongoError as error:
            print(f"Update operation failed: {error}")
            return 0

    def delete(self, query):
        """
        Delete documents that match the supplied query.

        Return the number of documents deleted.
        """

        if not isinstance(query, dict) or not query:
            return 0

        try:
            result = self.collection.delete_many(query)
            return result.deleted_count
        except PyMongoError as error:
            print(f"Delete operation failed: {error}")
            return 0