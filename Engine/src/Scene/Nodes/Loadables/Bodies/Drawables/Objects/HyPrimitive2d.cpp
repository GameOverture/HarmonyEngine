/**************************************************************************
 *	HyPrimitive2d.cpp
 *	
 *	Harmony Engine
 *	Copyright (c) 2013 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HyPrimitive2d.h"
#include "Scene/Nodes/Loadables/Bodies/Objects/HyEntity2d.h"
#include "HyEngine.h"
#include "Utilities/HyMath.h"

HyPrimitive2d::HyPrimitive2d(HyEntity2d *pParent /*= nullptr*/) :
	IHyDrawable2d(HYTYPE_Primitive, HyNodePath(), pParent),
	m_bUpdateShaderUniforms(true)
{
}

HyPrimitive2d::HyPrimitive2d(const HyPrimitive2d &copyRef) :
	IHyDrawable2d(copyRef),
	m_bUpdateShaderUniforms(true)
{
	operator=(copyRef);
}

HyPrimitive2d::~HyPrimitive2d(void)
{
	RemoveAllLayers();
}

HyPrimitive2d &HyPrimitive2d::operator=(const HyPrimitive2d &rhs)
{
	IHyDrawable2d::operator=(rhs);

	RemoveAllLayers();

	for(int i = 0; i < rhs.m_LayerList.size(); ++i)
		m_LayerList.push_back(HY_NEW Layer(*this, *rhs.m_LayerList[i]));

	return *this;
}

/*virtual*/ void HyPrimitive2d::CalcLocalBoundingShape(HyShape2d &shapeOut) /*override*/
{
	// Make b2AABB by combining each layer
	b2AABB combinedAabb = { {0,0}, {0,0} };
	HyMath::InvalidateAABB(combinedAabb);
	for(int i = 0; i < m_LayerList.size(); ++i)
	{
		const Layer &layerRef = *m_LayerList[i];
		if(layerRef.m_uiNumVerts > 0)
		{
			std::vector<b2Vec2> pointList;
			for(uint32 j = 0; j < layerRef.m_uiNumVerts; ++j)
				pointList.push_back({ layerRef.m_pVertBuffer[j].x, layerRef.m_pVertBuffer[j].y });
			b2AABB layerAabb = b2MakeAABB(pointList.data(), static_cast<int>(pointList.size()), 0.0f);

			if(b2IsValidAABB(combinedAabb) == false)
				combinedAabb = layerAabb;
			else
				combinedAabb = b2AABB_Union(combinedAabb, layerAabb);
		}
	}
	if(b2IsValidAABB(combinedAabb) == false)
	{
		shapeOut.SetAsNothing();
		return;
	}

	b2Vec2 vExtents = b2AABB_Extents(combinedAabb);
	b2Vec2 ptCenter = b2AABB_Center(combinedAabb);
	shapeOut.SetAsBox(HyRect(vExtents.x, vExtents.y, glm::vec2(ptCenter.x, ptCenter.y), 0.0f));
}

/*virtual*/ float HyPrimitive2d::GetWidth(float fPercent /*= 1.0f*/) /*override*/
{
	b2AABB aabb = GetSceneAABB();
	if(b2IsValidAABB(aabb))
		return (b2AABB_Extents(aabb).x * 2.0f) * fPercent;

	return 0.0f;
}

/*virtual*/ float HyPrimitive2d::GetHeight(float fPercent /*= 1.0f*/) /*override*/
{
	b2AABB aabb = GetSceneAABB();
	if(b2IsValidAABB(aabb))
		return (b2AABB_Extents(aabb).y * 2.0f) * fPercent;

	return 0.0f;
}

void HyPrimitive2d::GetCentroid(glm::vec2 &ptCentroidOut)
{
	b2AABB aabb = GetSceneAABB();
	if(b2IsValidAABB(aabb))
	{
		b2Vec2 ptCenter = b2AABB_Center(aabb);
		ptCentroidOut.x = ptCenter.x;
		ptCentroidOut.y = ptCenter.y;
	}
	else
		HySetVec(ptCentroidOut, 0.0f, 0.0f);
}

int32 HyPrimitive2d::GetNumLayers() const
{
	return static_cast<int32>(m_LayerList.size());
}

void HyPrimitive2d::SetNumLayers(int32 iNumLayers)
{
	while(GetNumLayers() < iNumLayers)
		SetAsNothing(-1);

	while(GetNumLayers() > iNumLayers)
		RemoveLayer(GetNumLayers() - 1);
}

HyFixtureType HyPrimitive2d::GetLayerType(int32 iLayerIndex) const
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogError("HyPrimitive2d::GetShapeType() failed - Invalid layer index");
		return HYFIXTURE_Nothing;
	}

	return m_LayerList[iLayerIndex]->m_eFixtureType;
}

int32 HyPrimitive2d::SetAsNothing(int32 iLayerIndex)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	DeleteLayerData(iLayerIndex);
	return iLayerIndex;
}

int32 HyPrimitive2d::SetAsLineSegment(int32 iLayerIndex, const glm::vec2 &pt1, const glm::vec2 &pt2, float fLineThickness)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	m_LayerList[iLayerIndex]->m_fLineThickness = fLineThickness;

	std::vector<glm::vec2> vertList;
	vertList.push_back(pt1);
	vertList.push_back(pt2);
	AssembleLineChain(iLayerIndex, vertList.data(), static_cast<uint32>(vertList.size()), false);

	Load();
	return iLayerIndex;
}

int32 HyPrimitive2d::SetAsLineChain(int32 iLayerIndex, const glm::vec2 *pVertices, uint32 uiNumVerts, bool bLoop, float fLineThickness)
{
	if(uiNumVerts < 2)
	{
		HyLogError("HyPrimitive2d::SetAsLineChain() failed - Line chains must be initialized with at least 2 vertices");
		return -1;
	}
	if(bLoop && uiNumVerts < 3)
	{
		HyLogError("HyPrimitive2d::SetAsLineChain() failed - Looping line chains must be initialized with at least 3 vertices");
		return -1;
	}

	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	m_LayerList[iLayerIndex]->m_fLineThickness = fLineThickness;

	AssembleLineChain(iLayerIndex, pVertices, uiNumVerts, bLoop);

	Load();
	return iLayerIndex;
}

int32 HyPrimitive2d::SetAsLineChain(int32 iLayerIndex, const std::vector<glm::vec2> &verticesList, bool bLoop, float fLineThickness)
{
	return SetAsLineChain(iLayerIndex, verticesList.data(), static_cast<uint32>(verticesList.size()), bLoop, fLineThickness);
}

int32 HyPrimitive2d::SetAsLineChain(int32 iLayerIndex, const HyChainData &chainData, float fLineThickness)
{
	return SetAsLineChain(iLayerIndex, chainData.pPointList, chainData.iCount, chainData.bLoop, fLineThickness);
}

int32 HyPrimitive2d::SetAsFixture(int32 iLayerIndex, const IHyFixture2d &fixtureRef, float fOutlineThickness)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	Layer &layerRef = *m_LayerList[iLayerIndex];
	layerRef.m_fLineThickness = fOutlineThickness;

	switch(fixtureRef.GetType())
	{
	case HYFIXTURE_Nothing:
		DeleteLayerData(iLayerIndex);
		break;

	case HYFIXTURE_Circle:
		AssembleCircle(iLayerIndex,
					   glm::vec2(static_cast<const HyShape2d &>(fixtureRef).GetAsCircle().center.x, static_cast<const HyShape2d &>(fixtureRef).GetAsCircle().center.y),
					   static_cast<const HyShape2d &>(fixtureRef).GetAsCircle().radius,
					   layerRef.m_uiNumSegments);
		break;

	case HYFIXTURE_LineSegment: {
		std::vector<glm::vec2> pointList;
		pointList.emplace_back(static_cast<const HyShape2d &>(fixtureRef).GetAsSegment().point1.x, static_cast<const HyShape2d &>(fixtureRef).GetAsSegment().point1.y);
		pointList.emplace_back(static_cast<const HyShape2d &>(fixtureRef).GetAsSegment().point2.x, static_cast<const HyShape2d &>(fixtureRef).GetAsSegment().point2.y);
		AssembleLineChain(iLayerIndex, pointList.data(), 2, false);
		break; }

	case HYFIXTURE_Polygon: {
		std::vector<glm::vec2> vertList;
		for(int32 i = 0; i < static_cast<const HyShape2d &>(fixtureRef).GetAsPolygon().count; ++i)
			vertList.emplace_back(static_cast<const HyShape2d &>(fixtureRef).GetAsPolygon().vertices[i].x, static_cast<const HyShape2d &>(fixtureRef).GetAsPolygon().vertices[i].y);
		AssemblePolygon(iLayerIndex, vertList.data(), static_cast<uint32>(vertList.size()));
		break; }

	case HYFIXTURE_Capsule:
		AssembleCapsule(iLayerIndex,
						glm::vec2(static_cast<const HyShape2d &>(fixtureRef).GetAsCapsule().center1.x, static_cast<const HyShape2d &>(fixtureRef).GetAsCapsule().center1.y),
						glm::vec2(static_cast<const HyShape2d &>(fixtureRef).GetAsCapsule().center2.x, static_cast<const HyShape2d &>(fixtureRef).GetAsCapsule().center2.y),
						static_cast<const HyShape2d &>(fixtureRef).GetAsCapsule().radius,
						layerRef.m_uiNumSegments);
		break;

	case HYFIXTURE_LineChain:
		AssembleLineChain(iLayerIndex,
						  static_cast<const HyChain2d &>(fixtureRef).GetChainData().pPointList,
						  static_cast<const HyChain2d &>(fixtureRef).GetChainData().iCount,
						  static_cast<const HyChain2d &>(fixtureRef).GetChainData().bLoop);
		break;

	default:
		HyLogError("HyPrimitive2d::AssembleData() - Unknown shape type: " << fixtureRef.GetType());
		break;
	}

	Load();
	return iLayerIndex;
}

int32 HyPrimitive2d::SetAsCircle(int32 iLayerIndex, float fRadius, float fOutlineThickness)
{
	return SetAsCircle(iLayerIndex, glm::vec2(0.0f, 0.0f), fRadius, fOutlineThickness);
}

int32 HyPrimitive2d::SetAsCircle(int32 iLayerIndex, const glm::vec2 &ptCenter, float fRadius, float fOutlineThickness)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	m_LayerList[iLayerIndex]->m_fLineThickness = fOutlineThickness;

	AssembleCircle(iLayerIndex, ptCenter, fRadius, m_LayerList[iLayerIndex]->m_uiNumSegments);

	Load();
	return iLayerIndex;
}

int32 HyPrimitive2d::SetAsPolygon(int32 iLayerIndex, const glm::vec2 *pVertexArray, uint32 uiCount, float fOutlineThickness)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	m_LayerList[iLayerIndex]->m_fLineThickness = fOutlineThickness;

	if(uiCount < 3)
		return SetAsNothing(iLayerIndex);

	float fWindingOrder = HyMath::WindingOrder(pVertexArray[0], pVertexArray[1], pVertexArray[2]);
	if(fWindingOrder == 0.0f)
		return SetAsNothing(iLayerIndex);

	AssemblePolygon(iLayerIndex, pVertexArray, uiCount);

	Load();
	return iLayerIndex;
}

int32 HyPrimitive2d::SetAsPolygon(int32 iLayerIndex, const std::vector<glm::vec2> &verticesList, float fOutlineThickness)
{
	return SetAsPolygon(iLayerIndex, verticesList.data(), static_cast<uint32>(verticesList.size()), fOutlineThickness);
}

int32 HyPrimitive2d::SetAsBox(int32 iLayerIndex, float fWidth, float fHeight, float fOutlineThickness )
{
	if(fWidth < 1.0f || fHeight < 1.0f)
		return SetAsNothing(iLayerIndex);

	std::vector<glm::vec2> verticesList;
	verticesList.emplace_back(-fWidth * 0.5f, -fHeight * 0.5f);
	verticesList.emplace_back(fWidth * 0.5f, -fHeight * 0.5f);
	verticesList.emplace_back(fWidth * 0.5f, fHeight * 0.5f);
	verticesList.emplace_back(-fWidth * 0.5f, fHeight * 0.5f);

	return SetAsPolygon(iLayerIndex, verticesList.data(), static_cast<uint32>(verticesList.size()), fOutlineThickness);
}

int32 HyPrimitive2d::SetAsBox(int32 iLayerIndex, const HyRect &rect, float fOutlineThickness)
{
	if(rect.GetWidth() < 1.0f || rect.GetHeight() < 1.0f)
		return SetAsNothing(iLayerIndex);

	glm::vec2 ptCenter = rect.GetCenter();
	b2Polygon boxPoly = b2MakeOffsetBox(rect.GetWidth(0.5f), rect.GetHeight(0.5f), {ptCenter.x, ptCenter.y}, b2MakeRot(glm::radians(rect.GetRotation())));

	std::vector<glm::vec2> verticesList;
	verticesList.emplace_back(boxPoly.vertices[0].x, boxPoly.vertices[0].y);
	verticesList.emplace_back(boxPoly.vertices[1].x, boxPoly.vertices[1].y);
	verticesList.emplace_back(boxPoly.vertices[2].x, boxPoly.vertices[2].y);
	verticesList.emplace_back(boxPoly.vertices[3].x, boxPoly.vertices[3].y);

	return SetAsPolygon(iLayerIndex, verticesList.data(), static_cast<uint32>(verticesList.size()), fOutlineThickness);
}

int32 HyPrimitive2d::SetAsCapsule(int32 iLayerIndex, const glm::vec2 &pt1, const glm::vec2 &pt2, float fRadius, float fOutlineThickness)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}

	m_LayerList[iLayerIndex]->m_fLineThickness = fOutlineThickness;

	AssembleCapsule(iLayerIndex, pt1, pt2, fRadius, m_LayerList[iLayerIndex]->m_uiNumSegments);

	Load();
	return iLayerIndex;
}

HyAnimVec2 *HyPrimitive2d::GetLayerOffset(int32 iLayerIndex) const
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogError("HyPrimitive2d::GetLayerOffset() failed - Invalid layer index");
		return nullptr;
	}
	return &m_LayerList[iLayerIndex]->m_Offset;
}

int32 HyPrimitive2d::SetLayerOffset(int32 iLayerIndex, float fX, float fY)
{
	return SetLayerOffset(iLayerIndex, glm::vec2(fX, fY));
}

int32 HyPrimitive2d::SetLayerOffset(int32 iLayerIndex, const glm::vec2 &vOffset)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}
	m_LayerList[iLayerIndex]->m_Offset.Set(vOffset);
	return iLayerIndex;
}

bool HyPrimitive2d::IsLayerVisible(int32 iLayerIndex) const
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogError("HyPrimitive2d::IsLayerVisible() failed - Invalid layer index");
		return false;
	}
	return m_LayerList[iLayerIndex]->m_bVisible;
}

int32 HyPrimitive2d::SetLayerVisible(int32 iLayerIndex, bool bVisible)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}
	m_LayerList[iLayerIndex]->m_bVisible = bVisible;
	return iLayerIndex;
}

HyColor HyPrimitive2d::GetLayerColor(int32 iLayerIndex) const
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogError("HyPrimitive2d::GetLayerColor() failed - Invalid layer index");
		return HyColor::White;
	}
	return m_LayerList[iLayerIndex]->m_Color;
}

int32 HyPrimitive2d::SetLayerColor(int32 iLayerIndex, HyColor color)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}
	m_LayerList[iLayerIndex]->m_Color = color;
	return iLayerIndex;
}

HyAnimVec1 *HyPrimitive2d::GetLayerAlpha(int32 iLayerIndex)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogError("HyPrimitive2d::GetLayerAlpha() failed - Invalid layer index");
		return nullptr;
	}
	return &m_LayerList[iLayerIndex]->m_Alpha;
}

int32 HyPrimitive2d::SetLayerAlpha(int32 iLayerIndex, float fAlpha)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		iLayerIndex = static_cast<int32>(m_LayerList.size());	// If index is out of bounds, add a new layer at the end
		m_LayerList.push_back(HY_NEW Layer(*this));
	}
	m_LayerList[iLayerIndex]->m_Alpha.Set(fAlpha);
	return iLayerIndex;
}

uint32 HyPrimitive2d::GetNumVerts(int32 iLayerIndex) const
{
	return m_LayerList[iLayerIndex]->m_uiNumVerts;
}

const glm::vec2 *HyPrimitive2d::GetVerts(int32 iLayerIndex) const
{
	return m_LayerList[iLayerIndex]->m_pVertBuffer;
}

bool HyPrimitive2d::IsOutline(int32 iLayerIndex)
{
	return m_LayerList[iLayerIndex]->m_fLineThickness > 0.0f;
}

float HyPrimitive2d::GetLineThickness(int32 iLayerIndex) const
{
	return m_LayerList[iLayerIndex]->m_fLineThickness;
}

void HyPrimitive2d::RemoveLayer(int32 iLayerIndex)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogWarning("HyPrimitive2d::RemoveLayer() - Invalid layer index");
		return;
	}
	DeleteLayerData(iLayerIndex);
	delete m_LayerList[iLayerIndex];
	m_LayerList.erase(m_LayerList.begin() + iLayerIndex);
	m_bUpdateShaderUniforms = true;
	SetDirty(DIRTY_SceneAABB);
}

void HyPrimitive2d::RemoveAllLayers()
{
	while(m_LayerList.empty() == false)
		RemoveLayer(0);

	m_bUpdateShaderUniforms = true;
	m_ShaderUniforms.Clear();
}

/*virtual*/ bool HyPrimitive2d::IsLoadDataValid() /*override*/
{
	return true;
}

/*virtual*/ IHyNode2d *HyPrimitive2d::OnClone(uint32 uiCloneFlags) /*override*/
{
	return HY_NEW HyPrimitive2d(*this);
}

/*virtual*/ void HyPrimitive2d::SetDirty(uint32 uiDirtyFlags) /*override*/
{
	IHyDrawable2d::SetDirty(uiDirtyFlags);

	if(uiDirtyFlags & DIRTY_Transform | DIRTY_Color)
		m_bUpdateShaderUniforms = true;
}

/*virtual*/ bool HyPrimitive2d::OnIsValidToRender() /*override*/
{
	for(int i = 0; i < m_LayerList.size(); ++i)
	{
		const Layer &layerRef = *m_LayerList[i];
		if(layerRef.m_bVisible && layerRef.m_uiNumVerts > 0 && layerRef.m_pVertBuffer != nullptr)
			return true;
	}

	return false;
}

/*virtual*/ void HyPrimitive2d::OnUpdateUniforms(float fExtrapolatePercent) /*override*/
{
	// TODO: get rid of this check and improve m_ShaderUniforms
	if(m_bUpdateShaderUniforms)
	{
		glm::mat4 mtx = GetSceneTransform(fExtrapolatePercent);

		m_ShaderUniforms.Set("u_transform_mtx", mtx);
		//m_ShaderUniforms.Set("u_color", vTop);

		m_bUpdateShaderUniforms = false;
	}
}

/*virtual*/ void HyPrimitive2d::PrepRenderStage(uint32 uiStageIndex, HyRenderMode &eRenderModeOut, HyBlendMode &eBlendModeOut, uint32 &uiNumInstancesOut, uint32 &uiNumVerticesPerInstOut, bool &bIsBatchable) /*override*/
{
	eRenderModeOut = HYRENDERMODE_Triangles;
	eBlendModeOut = HYBLENDMODE_Normal;

	// TODO: Do stages with circle batching (and its own shader)
	uiNumVerticesPerInstOut = 3;
	uiNumInstancesOut = 0;
	for(int iLayerIndex = 0; iLayerIndex < m_LayerList.size(); ++iLayerIndex)
	{
		const Layer &layerRef = *m_LayerList[iLayerIndex];
		if(layerRef.m_bVisible && layerRef.m_uiNumVerts > 0 && layerRef.m_pVertBuffer != nullptr)
			uiNumInstancesOut += layerRef.m_uiNumVerts / uiNumVerticesPerInstOut;
	}
	bIsBatchable = true;
}

/*virtual*/ bool HyPrimitive2d::WriteVertexData(uint32 uiNumInstances, HyVertexBuffer &vertexBufferRef, float fExtrapolatePercent) /*override*/
{
	// TODO: Get rid of top/bot color
	glm::vec3 vTop = CalculateTopTint(fExtrapolatePercent);
	//glm::vec3 vBot = CalculateBotTint(fExtrapolatePercent);
	glm::vec4 vTopColor;
	vTopColor.x = vTop.x;
	vTopColor.y = vTop.y;
	vTopColor.z = vTop.z;
	vTopColor.a = CalculateAlpha(fExtrapolatePercent);
	//glm::vec4 vBotColor;
	//vBotColor.x = vBot.x;
	//vBotColor.y = vBot.y;
	//vBotColor.z = vBot.z;
	//vBotColor.a = vTopColor.a;

	for(int iLayerIndex = 0; iLayerIndex < m_LayerList.size(); ++iLayerIndex)
	{
		Layer &layerRef = *m_LayerList[iLayerIndex];
		if(layerRef.m_bVisible && layerRef.m_uiNumVerts > 0 && layerRef.m_pVertBuffer != nullptr)
		{
			glm::vec4 layerColor = vTopColor;
			layerColor.x *= layerRef.m_Color.GetRedF();
			layerColor.y *= layerRef.m_Color.GetGreenF();
			layerColor.z *= layerRef.m_Color.GetBlueF();
			layerColor.a *= layerRef.m_Alpha.Get();
			for(uint32 iVertIndex = 0; iVertIndex < layerRef.m_uiNumVerts; ++iVertIndex)
			{
				glm::vec2 ptVert = layerRef.m_pVertBuffer[iVertIndex] + layerRef.m_Offset.Get();
				vertexBufferRef.AppendVertexData(&ptVert, sizeof(glm::vec2));
				vertexBufferRef.AppendVertexData(&layerColor, sizeof(glm::vec4)); // TODO: Cache bot most and top most vertices and use that to mix color between vTopColor and vBotColor for a vertical gradient effect
			}
		}
	}

	return true;
}

void HyPrimitive2d::DeleteLayerData(int32 iLayerIndex)
{
	if(iLayerIndex < 0 || iLayerIndex >= m_LayerList.size())
	{
		HyLogWarning("HyPrimitive2d::ClearVertexData() - Invalid layer index: " << iLayerIndex);
		return;
	}
	Layer &layerRef = *m_LayerList[iLayerIndex];

	delete[] layerRef.m_pVertBuffer;
	layerRef.m_pVertBuffer = nullptr;
	layerRef.m_uiNumVerts = 0;
	layerRef.m_eFixtureType = HYFIXTURE_Nothing;

	m_bUpdateShaderUniforms = true;
	SetDirty(DIRTY_SceneAABB);
}

void HyPrimitive2d::AssembleLineChain(int32 iLayerIndex, const glm::vec2 *pVertexList, uint32 uiNumVertices, bool bLoop)
{
	//HyAssert(uiNumVertices > 1, "HyPrimitive2d::SetAsLineChain was passed an empty vertexList or a vertexList of only '1' vertex");
	HyAssert(bLoop == false || uiNumVertices > 2, "HyPrimitive2d::SetAsLineChain - Looping line chains must have at least 3 vertices");
	
	DeleteLayerData(iLayerIndex);
	if(uiNumVertices <= 1)
		return;

	if(bLoop && HyCompareFloat(pVertexList[0].x, pVertexList[uiNumVertices - 1].x) && HyCompareFloat(pVertexList[0].y, pVertexList[uiNumVertices - 1].y))
		uiNumVertices--; // AssembleLineChain will make this connection as bLoop is true

	Layer &layerRef = *m_LayerList[iLayerIndex];
	layerRef.m_uiNumVerts = (bLoop ? uiNumVertices : (uiNumVertices-1)) * 6;
	layerRef.m_pVertBuffer = HY_NEW glm::vec2[layerRef.m_uiNumVerts];
	layerRef.m_eFixtureType = HYFIXTURE_LineChain;

	uint32 uiBufferIndex = 0;

	std::vector<glm::vec2> vertList;
	for(uint32 iIndex = 0; iIndex < uiNumVertices - 1; ++iIndex)
	{
		glm::vec2 vDir = glm::normalize(pVertexList[iIndex + 1] - pVertexList[iIndex]);
		glm::vec2 ptExtents[4];
		
		ptExtents[0] = { vDir.y, -vDir.x };
		ptExtents[0] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[0] += pVertexList[iIndex];

		ptExtents[1] = { -vDir.y, vDir.x };
		ptExtents[1] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[1] += pVertexList[iIndex];

		ptExtents[2] = { -vDir.y, vDir.x };
		ptExtents[2] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[2] += pVertexList[iIndex + 1];

		ptExtents[3] = { vDir.y, -vDir.x };
		ptExtents[3] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[3] += pVertexList[iIndex + 1];

		for(uint32 i = 1; i < 3; ++i)
		{
			layerRef.m_pVertBuffer[uiBufferIndex].x = ptExtents[0].x;
			layerRef.m_pVertBuffer[uiBufferIndex].y = ptExtents[0].y;
			uiBufferIndex++;

			layerRef.m_pVertBuffer[uiBufferIndex].x = ptExtents[i].x;
			layerRef.m_pVertBuffer[uiBufferIndex].y = ptExtents[i].y;
			uiBufferIndex++;

			layerRef.m_pVertBuffer[uiBufferIndex].x = ptExtents[i + 1].x;
			layerRef.m_pVertBuffer[uiBufferIndex].y = ptExtents[i + 1].y;
			uiBufferIndex++;
		}
	}

	if(bLoop)
	{
		int iFinalIndex = uiNumVertices - 1;
		glm::vec2 vDir = glm::normalize(pVertexList[0] - pVertexList[iFinalIndex]);
		glm::vec2 ptExtents[4];
		
		ptExtents[0] = { vDir.y, -vDir.x };
		ptExtents[0] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[0] += pVertexList[iFinalIndex];

		ptExtents[1] = { -vDir.y, vDir.x };
		ptExtents[1] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[1] += pVertexList[iFinalIndex];

		ptExtents[2] = { -vDir.y, vDir.x };
		ptExtents[2] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[2] += pVertexList[0];

		ptExtents[3] = { vDir.y, -vDir.x };
		ptExtents[3] *= (layerRef.m_fLineThickness * 0.5f);
		ptExtents[3] += pVertexList[0];

		for(uint32 i = 1; i < 3; ++i)
		{
			layerRef.m_pVertBuffer[uiBufferIndex].x = ptExtents[0].x;
			layerRef.m_pVertBuffer[uiBufferIndex].y = ptExtents[0].y;
			uiBufferIndex++;

			layerRef.m_pVertBuffer[uiBufferIndex].x = ptExtents[i].x;
			layerRef.m_pVertBuffer[uiBufferIndex].y = ptExtents[i].y;
			uiBufferIndex++;

			layerRef.m_pVertBuffer[uiBufferIndex].x = ptExtents[i + 1].x;
			layerRef.m_pVertBuffer[uiBufferIndex].y = ptExtents[i + 1].y;
			uiBufferIndex++;
		}
	}
}

void HyPrimitive2d::AssembleCircle(int32 iLayerIndex, glm::vec2 ptCenter, float fRadius, uint32 uiSegments)
{
	DeleteLayerData(iLayerIndex);

	const float k_segments = static_cast<float>(uiSegments);
	const float k_increment = 2.0f * glm::pi<float>() / k_segments;
	float sinInc = sinf(k_increment);
	float cosInc = cosf(k_increment);
	glm::vec2 r1(cosInc, sinInc);
	glm::vec2 v1 = ptCenter + fRadius * r1;

	Layer &layerRef = *m_LayerList[iLayerIndex];

	if(layerRef.m_fLineThickness <= 0.0f) // Solid Circle
	{
		layerRef.m_uiNumVerts = static_cast<uint32>(k_segments) * 3;
		layerRef.m_pVertBuffer = HY_NEW glm::vec2[layerRef.m_uiNumVerts];
		layerRef.m_eFixtureType = HYFIXTURE_Circle;

		//m_RenderState.SetShaderId(HYSHADERPROG_Primitive);
		//m_RenderState.SetNumVerticesPerInstance(uiNumVerts);

		uint32 uiBufferIndex = 0;
		for(int32 i = 0; i < k_segments; ++i)
		{
			// Perform rotation to avoid additional trigonometry.
			glm::vec2 r2;
			r2.x = cosInc * r1.x - sinInc * r1.y;
			r2.y = sinInc * r1.x + cosInc * r1.y;
			glm::vec2 v2 = ptCenter + fRadius * r2;

			layerRef.m_pVertBuffer[uiBufferIndex++] = ptCenter;
			layerRef.m_pVertBuffer[uiBufferIndex++] = v1;
			layerRef.m_pVertBuffer[uiBufferIndex++] = v2;

			r1 = r2;
			v1 = v2;
		}
	}
	else // Circle Outline
	{
		r1.x = 1.0f;
		r1.y = 0.0f;
		v1 = ptCenter + fRadius * r1;

		std::vector<glm::vec2> vertexList;
		vertexList.push_back({ v1.x, v1.y });
		
		for(int32 i = 0; i < k_segments; ++i)
		{
			glm::vec2 r2;
			r2.x = cosInc * r1.x - sinInc * r1.y;
			r2.y = sinInc * r1.x + cosInc * r1.y;
			glm::vec2 v2 = ptCenter + fRadius * r2;

			vertexList.push_back({ v2.x, v2.y });

			//m_lines->Vertex(v1, color);
			//m_lines->Vertex(v2, color);
			r1 = r2;
			//v1 = v2;
		}

		AssembleLineChain(iLayerIndex, &vertexList[0], static_cast<uint32>(vertexList.size()), true);
	}
}

void HyPrimitive2d::AssemblePolygon(int32 iLayerIndex, const glm::vec2 *pVertexList, uint32 uiNumVertices)
{
	HyAssert(uiNumVertices >= 3, "HyPrimitive2d::AssemblePolygon was passed an invalid vertexList with less than 3 vertices");
	float fWindingOrder = HyMath::WindingOrder(pVertexList[0], pVertexList[1], pVertexList[2]);
	HyAssert(fWindingOrder != 0.0f, "HyPrimitive2d::AssemblePolygon was passed an invalid vertexList with collinear vertices");

	DeleteLayerData(iLayerIndex);

	Layer &layerRef = *m_LayerList[iLayerIndex];

	if(layerRef.m_fLineThickness <= 0.0f)
	{
		std::vector<glm::vec2> vertList(pVertexList, pVertexList + uiNumVertices);

		// Ensure CCW
		if(fWindingOrder < 0.0f)
			std::reverse(vertList.begin(), vertList.end());

		std::vector<HyTriangle2d> triangleList = HyMath::Triangulate(vertList);

		layerRef.m_uiNumVerts = static_cast<uint32>(triangleList.size()) * 3;
		layerRef.m_pVertBuffer = HY_NEW glm::vec2[layerRef.m_uiNumVerts];
		layerRef.m_eFixtureType = HYFIXTURE_Polygon;

		uint32 uiBufferIndex = 0;
		for(int32 i = 0; i < triangleList.size(); ++i)
		{
			layerRef.m_pVertBuffer[uiBufferIndex++] = triangleList[i].m_ptA;
			layerRef.m_pVertBuffer[uiBufferIndex++] = triangleList[i].m_ptB;
			layerRef.m_pVertBuffer[uiBufferIndex++] = triangleList[i].m_ptC;
		}
	}
	else // Polygon Outline
		AssembleLineChain(iLayerIndex, pVertexList, uiNumVertices, true);
}

void HyPrimitive2d::AssembleCapsule(int32 iLayerIndex, const glm::vec2 &ptCenter1, const glm::vec2 &ptCenter2, float fRadius, uint32 uiSegments)
{
	DeleteLayerData(iLayerIndex);

	Layer &layerRef = *m_LayerList[iLayerIndex];

	if(layerRef.m_fLineThickness <= 0.0f) // Solid Capsule
	{
		// Direction and normal
		glm::vec2 dir = glm::normalize(ptCenter2 - ptCenter1);
		glm::vec2 normal = glm::vec2(-dir.y, dir.x);
		glm::vec2 offset = normal * fRadius;

		// Rectangle corners
		glm::vec2 p0 = ptCenter1 + offset;
		glm::vec2 p1 = ptCenter2 + offset;
		glm::vec2 p2 = ptCenter2 - offset;
		glm::vec2 p3 = ptCenter1 - offset;

		// Add rectangle as two triangles
		std::vector<glm::vec2> verts;
		verts.push_back(p0);
		verts.push_back(p1);
		verts.push_back(p2);

		verts.push_back(p2);
		verts.push_back(p3);
		verts.push_back(p0);

		// Circle caps
		// TODO: Make semi-circles instead
		const float k_segments = static_cast<float>(uiSegments);
		const float k_increment = 2.0f * glm::pi<float>() / k_segments;
		float sinInc = sinf(k_increment);
		float cosInc = cosf(k_increment);

		// ptCenter1
		glm::vec2 r1(cosInc, sinInc);
		glm::vec2 v1 = ptCenter1 + fRadius * r1;
		for(int32 i = 0; i < k_segments; ++i)
		{
			glm::vec2 r2;
			r2.x = cosInc * r1.x - sinInc * r1.y;
			r2.y = sinInc * r1.x + cosInc * r1.y;
			glm::vec2 v2 = ptCenter1 + fRadius * r2;
			verts.push_back(ptCenter1);
			verts.push_back(v1);
			verts.push_back(v2);
			r1 = r2;
			v1 = v2;
		}

		// ptCenter2
		r1.x = 1.0f;
		r1.y = 0.0f;
		v1 = ptCenter2 + fRadius * r1;
		for(int32 i = 0; i < k_segments; ++i)
		{
			glm::vec2 r2;
			r2.x = cosInc * r1.x - sinInc * r1.y;
			r2.y = sinInc * r1.x + cosInc * r1.y;
			glm::vec2 v2 = ptCenter2 + fRadius * r2;
			verts.push_back(ptCenter2);
			verts.push_back(v1);
			verts.push_back(v2);
			r1 = r2;
			v1 = v2;
		}

		// Output
		layerRef.m_uiNumVerts = static_cast<uint32_t>(verts.size());
		layerRef.m_pVertBuffer = HY_NEW glm::vec2[layerRef.m_uiNumVerts];
		layerRef.m_eFixtureType = HYFIXTURE_Capsule;

		std::copy(verts.begin(), verts.end(), layerRef.m_pVertBuffer);
	}
	else // Capsule Outline
	{
		glm::vec2 vDir = glm::normalize(ptCenter2 - ptCenter1) * -fRadius;
		glm::vec2 vPerpendicularExtent = glm::vec2(-vDir.y, vDir.x);
		glm::vec2 v45DegreeExtent = (vDir + vPerpendicularExtent) * 0.70710678f; // sin(45) == cos(45) == 0.70710678
		glm::vec2 vOther45DegreeExtent = (vDir - vPerpendicularExtent) * 0.70710678f;

		std::vector<glm::vec2> vertexList;
		vertexList.reserve(10);
		vertexList.push_back(ptCenter1 + vDir); // Start at top of first circle cap
		vertexList.push_back(ptCenter1 + v45DegreeExtent); // Then go to 45 degree angle of the first circle caps
		vertexList.push_back(ptCenter1 + vPerpendicularExtent); // Then go to one side of the rectangle
		vertexList.push_back(ptCenter2 + vPerpendicularExtent); // Then go to the other side of the rectangle
		vertexList.push_back(ptCenter2 - vOther45DegreeExtent); // Then go to 45 degree angle of the second circle cap
		vertexList.push_back(ptCenter2 - vDir); // Then go to the top of the second circle cap
		vertexList.push_back(ptCenter2 - v45DegreeExtent); // Then go to 45 degree angle of the second circle cap
		vertexList.push_back(ptCenter2 - vPerpendicularExtent); // Then go to one side of the rectangle
		vertexList.push_back(ptCenter1 - vPerpendicularExtent); // Then go to the other side of the rectangle
		vertexList.push_back(ptCenter1 + vOther45DegreeExtent); // Then go to 45 degree angle of the first circle caps

		AssembleLineChain(iLayerIndex, vertexList.data(), static_cast<uint32>(vertexList.size()), true);
	}
}
