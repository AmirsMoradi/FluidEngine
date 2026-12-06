from fastapi.testclient import TestClient
from fluid_api.main import app

client = TestClient(app)


def test_health() -> None:
    assert client.get('/api/v1/health').json()['status'] == 'ok'


def test_pipe() -> None:
    response = client.post('/api/v1/pipe', json={'flow_lps': 2})
    assert response.status_code == 200, response.text
    assert response.json()['head_loss_m'] > 0
    assert client.post('/api/v1/pipe', json={'flow_lps': 2, 'extra': 1}).status_code == 422


def test_network() -> None:
    payload = {'nodes': [{'id': 'A', 'fixed': True, 'head': 20}, {'id': 'B', 'demand_lps': 2}],
               'edges': [{'id': 'P', 'source': 'A', 'target': 'B'}]}
    response = client.post('/api/v1/network/solve', json=payload)
    assert response.status_code == 200, response.text
    assert abs(response.json()['edges'][0]['flow_lps'] - 2) < 1e-7
    payload['edges'] = []
    assert client.post('/api/v1/network/solve', json=payload).status_code == 422


def test_tools() -> None:
    calls = [('/tank/drain', {'area': 1, 'diameter': .02, 'cd': .6, 'initial_level': 1, 'final_level': 0}),
             ('/surge', {'length': 100, 'wave_speed': 1000, 'velocity_change': 1, 'closure_time': .1, 'initial_gauge_kpa': 200}),
             ('/pumps/select', {'static_head': 10, 'resistance': .1, 'target': 4, 'hours': 1000, 'tariff': .2, 'candidates': [{'id': 'M', 'pump': {'shutoff_head': 20, 'curve_k': .3, 'max_flow_lps': 8, 'efficiency': .8}, 'npshr_m': 2}]}),
             ('/diameters/optimize', {'flow_lps': 2, 'static_head': 0, 'efficiency': .8, 'hours': 1000, 'tariff': .2, 'years': 5, 'max_velocity': 3, 'options': [{'diameter': .05, 'installed_cost': 100}]})]
    for path, data in calls:
        result = client.post('/api/v1' + path, json=data)
        assert result.status_code == 200, result.text
