"""Grazioso Salvare dashboard with database-backed paging."""
import base64
from pathlib import Path
from dash import Dash, dcc, html, dash_table, Input, Output
import dash_leaflet as dl
import plotly.express as px
from animal_shelter import AnimalShelter
from rescue_filters import build_filter, PROFILES

# Credentials are read from environment variables, never stored in source code.
db = AnimalShelter()
app = Dash(__name__)
logo = Path(__file__).with_name("Grazioso Salvare Logo.png")
image_src = "data:image/png;base64," + base64.b64encode(logo.read_bytes()).decode("ascii")
COLUMNS = ["animal_id", "name", "animal_type", "breed", "sex_upon_outcome",
           "age_upon_outcome_in_weeks", "location_lat", "location_long"]

app.layout = html.Div([
    html.Center(html.A(html.Img(src=image_src, style={"height": "120px"}),
                       href="https://www.snhu.edu", target="_blank")),
    html.H2("Grazioso Salvare — Rescue Candidate Dashboard"),
    html.P("Dibbesh Banjade | CS 499 Database Enhancement"),
    dcc.RadioItems(id="rescue", options=[{"label": k, "value": k} for k in [*PROFILES, "Reset"]],
                   value="Reset", inline=True),
    html.P(id="result-count"),
    dash_table.DataTable(id="animals", columns=[{"name": c.replace("_", " ").title(), "id": c} for c in COLUMNS],
                         page_action="custom", page_current=0, page_size=10,
                         sort_action="none", row_selectable="single", selected_rows=[0],
                         style_table={"overflowX": "auto"}, style_cell={"textAlign": "left"}),
    dcc.Graph(id="breed-chart"),
    html.Div(id="map-area"),
    html.P(id="error-message", style={"color": "firebrick"})
], style={"maxWidth": "1100px", "margin": "auto", "fontFamily": "Arial"})


@app.callback(Output("animals", "data"), Output("animals", "page_count"),
              Output("result-count", "children"), Output("error-message", "children"),
              Input("rescue", "value"), Input("animals", "page_current"), Input("animals", "page_size"))
def load_table(rescue, page, size):
    try:
        query = build_filter(rescue)
        total = db.count(query)
        rows = db.read_page(query, page, size)
        return rows, max(1, (total + size - 1) // size), f"Matching animals: {total}", ""
    except Exception:
        return [], 1, "Matching animals unavailable", "Could not read the database. Check the connection."


@app.callback(Output("animals", "page_current"), Input("rescue", "value"))
def reset_page(_rescue):
    return 0


@app.callback(Output("breed-chart", "figure"), Input("rescue", "value"))
def update_chart(rescue):
    try:
        summary = db.breed_counts(build_filter(rescue))
        if summary:
            return px.pie(names=[r["_id"] or "Unknown" for r in summary],
                          values=[r["count"] for r in summary], title="Top breeds in this rescue group")
    except Exception:
        pass
    return px.pie(title="No breed data available")


@app.callback(Output("map-area", "children"), Input("animals", "data"), Input("animals", "selected_rows"))
def update_map(rows, selected):
    if not rows:
        return html.P("No animal selected for the map.")
    index = selected[0] if selected and 0 <= selected[0] < len(rows) else 0
    item = rows[index]
    try:
        latitude, longitude = float(item["location_lat"]), float(item["location_long"])
        if not (-90 <= latitude <= 90 and -180 <= longitude <= 180):
            raise ValueError("Coordinates out of range")
    except (TypeError, ValueError, KeyError):
        return html.P("Location not available for this animal.")
    return dl.Map(center=[latitude, longitude], zoom=11, style={"height": "350px"},
                  children=[dl.TileLayer(), dl.Marker(position=[latitude, longitude],
                  children=[dl.Tooltip(str(item.get("name") or "Animal"))])])


if __name__ == "__main__":
    app.run(debug=False)
